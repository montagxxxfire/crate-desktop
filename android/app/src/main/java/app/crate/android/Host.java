package app.crate.android;

import android.content.ClipData;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Environment;
import android.os.storage.StorageManager;
import android.os.storage.StorageVolume;
import android.provider.DocumentsContract;
import android.system.ErrnoException;
import android.system.Os;
import android.system.OsConstants;
import android.system.StructStat;
import android.util.Base64;
import android.util.Log;
import android.webkit.MimeTypeMap;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;

import androidx.core.content.FileProvider;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;

/** Answers the page: its own files, the user's sound files, and the calls made in assets/android/shim.js. */
final class Host {
    /** A made-up address reserved for Android apps; every request to it is answered here, none leaves the phone. */
    static final String ORIGIN = "https://appassets.androidplatform.net";
    private static final long MAX_READ = 512L << 20;
    private static final int MAX_OUTPUT = 32 << 20;

    interface Port { void post(String text); }
    interface Answer { void ok(Object value); }

    static final class Failure extends Exception {
        final String code;
        Failure(String code, String msg) { super(msg); this.code = code; }
    }

    private final MainActivity app;
    private final ExecutorService files = Executors.newFixedThreadPool(4), commands = Executors.newCachedThreadPool();
    private final File home = Environment.getExternalStorageDirectory();

    Host(MainActivity app) { this.app = app; }
    void close() { files.shutdown(); commands.shutdownNow(); }

    // ---------- pages, fonts and sounds ----------
    WebResourceResponse serve(WebResourceRequest r) {
        Uri u = r.getUrl();
        String path = u.getPath();
        if (!u.toString().startsWith(ORIGIN + "/") || path == null) {
            // blob: and data: never come here; anything else would be the network.
            return "https".equals(u.getScheme()) || "http".equals(u.getScheme()) ? reply(403, "Forbidden", "text/plain", new byte[0]) : null;
        }
        if (path.equals("/__fs/read")) {
            try {
                File f = file(u.getQueryParameter("p"));
                if (f.isDirectory()) throw new Failure("EISDIR", "is a folder: " + f);
                StructStat st = Os.stat(f.getPath());
                if (st.st_size > MAX_READ) throw new Failure("EFBIG", "too big to open: " + f.getName());
                WebResourceResponse w = new WebResourceResponse("application/octet-stream", null, new FileInputStream(f));
                w.setResponseHeaders(Map.of("Cache-Control", "no-store", "Content-Length", String.valueOf(st.st_size)));
                return w;
            } catch (Exception e) {
                Failure x = failure(e);
                return reply(404, "Not Found", "application/json", error(x).toString().getBytes(StandardCharsets.UTF_8));
            }
        }
        String name = path.substring(1);
        try (InputStream in = app.getAssets().open(name)) {
            byte[] b = all(in, Integer.MAX_VALUE);
            if (name.equals("crate.html")) b = page(new String(b, StandardCharsets.UTF_8)).getBytes(StandardCharsets.UTF_8);
            return reply(200, "OK", mime(name), b);
        } catch (IOException e) {
            return reply(404, "Not Found", "text/plain", new byte[0]);
        }
    }

    /** The page as it is, with the bridge first and the phone layout last. */
    static String page(String html) {
        int head = html.toLowerCase(java.util.Locale.ROOT).indexOf("<head");
        int at = head < 0 ? 0 : html.indexOf('>', head) + 1;
        html = html.substring(0, at) + "<script src=\"/android/shim.js\"></script>" + html.substring(at);
        String tail = "<link rel=\"stylesheet\" href=\"/android/phone.css\"><script src=\"/android/phone.js\"></script>";
        int end = html.lastIndexOf("</body>");
        return end < 0 ? html + tail : html.substring(0, end) + tail + html.substring(end);
    }

    private static WebResourceResponse reply(int status, String reason, String mime, byte[] body) {
        boolean text = mime.startsWith("text/") || mime.equals("application/json");
        return new WebResourceResponse(mime, text ? "utf-8" : null, status, reason, Map.of("Cache-Control", "no-store"), new ByteArrayInputStream(body));
    }

    private static String mime(String name) {
        if (name.endsWith(".html")) return "text/html";
        if (name.endsWith(".css")) return "text/css";
        if (name.endsWith(".js")) return "text/javascript";
        if (name.endsWith(".woff2")) return "font/woff2";
        return "application/octet-stream";
    }

    // ---------- calls ----------
    void handle(String text, Port port) {
        final JSONObject m;
        final int id;
        try { m = new JSONObject(text); id = m.getInt("id"); } catch (JSONException e) { return; }
        String op = m.optString("op");
        Answer ok = v -> post(port, id, v);
        if (op.equals("perm.request")) { app.runOnUiThread(() -> app.askForFiles(ok)); return; }
        try {
            (op.equals("exec") ? commands : files).execute(() -> {
                try { ok.ok(run(op, m)); } catch (Exception e) {
                    JSONObject o = error(failure(e));
                    try { o.put("id", id).put("ok", false); } catch (JSONException impossible) { return; }
                    port.post(o.toString());
                }
            });
        } catch (java.util.concurrent.RejectedExecutionException closing) { Log.i(MainActivity.TAG, "closing, dropped " + op); }
    }

    private static void post(Port port, int id, Object v) {
        try { port.post(new JSONObject().put("id", id).put("ok", true).put("v", v == null ? JSONObject.NULL : v).toString()); }
        catch (JSONException e) { Log.e(MainActivity.TAG, "answer", e); }
    }

    private Object run(String op, JSONObject m) throws Exception {
        switch (op) {
            case "os.home": return home.getPath();
            case "os.volumes": return volumes();
            case "perm.state": return app.canReadFiles();
            case "window.color": { int c = Color.parseColor(m.getString("c")); app.runOnUiThread(() -> app.color(c)); return null; }
            case "shell.show": show(file(m.getString("p"))); return null;
            case "pocketkit.open": {
                JSONArray a = m.optJSONArray("folders");
                String[] f = new String[a == null ? 0 : a.length()];
                for (int i = 0; i < f.length; i++) f[i] = a.getString(i);
                app.runOnUiThread(() -> app.start(new Intent(app, PocketKitActivity.class).putExtra(PocketKitActivity.FOLDERS, f)));
                return null;
            }
            case "exec": return exec(m.getString("c"), m.optLong("timeout"));
        }
        File f = file(m.getString("p"));
        switch (op) {
            case "fs.exists": return f.exists();
            case "fs.readdir": return list(f);
            case "fs.stat": {
                StructStat s = Os.stat(f.getPath());
                return new JSONObject().put("size", s.st_size).put("mtimeMs", s.st_mtime * 1000.0).put("isFile", OsConstants.S_ISREG(s.st_mode)).put("isDirectory", OsConstants.S_ISDIR(s.st_mode)).put("isSymbolicLink", false);
            }
            case "fs.mkdir":
                if (m.optBoolean("recursive")) { if (!f.isDirectory() && !f.mkdirs() && !f.isDirectory()) throw denied(f, "can't make folder"); }
                else Os.mkdir(f.getPath(), 0770);
                return null;
            case "fs.tmp": {
                File dir = f.getParentFile();
                if (dir == null || !dir.isDirectory()) throw new Failure(app.canReadFiles() ? "ENOENT" : "EACCES", "no such folder: " + dir);
                File t = new File(dir, ".crate-" + UUID.randomUUID() + ".tmp");
                new FileOutputStream(t).close();
                return t.getPath();
            }
            case "fs.append":
                try (FileOutputStream o = new FileOutputStream(f, true)) { o.write(Base64.decode(m.getString("d"), Base64.DEFAULT)); }
                return null;
            case "fs.rename": Os.rename(f.getPath(), file(m.getString("to")).getPath()); return null;
            case "fs.rm":
                if (!f.exists()) { if (m.optBoolean("force")) return null; throw new Failure("ENOENT", "no such file: " + f); }
                if (f.isDirectory() && !m.optBoolean("recursive")) throw new Failure("EISDIR", "is a folder: " + f);
                if (f.equals(home) || home.getPath().startsWith(f.getPath() + "/")) throw new Failure("EPERM", "won't delete " + f);
                remove(f);
                return null;
            default: throw new Failure("ENOSYS", op + " isn't available on Android");
        }
    }

    private File file(String p) throws Failure {
        if (p == null || p.isEmpty() || p.indexOf('\0') >= 0) throw new Failure("EINVAL", "bad path");
        if (p.equals("~")) return home;
        if (p.startsWith("~/")) return new File(home, p.substring(2));
        return p.startsWith("/") ? new File(p) : new File(home, p);
    }

    private JSONArray list(File d) throws Exception {
        File[] fs = d.listFiles();
        if (fs == null) {
            if (d.exists() && !d.isDirectory()) throw new Failure("ENOTDIR", "not a folder: " + d);
            throw denied(d, "can't open folder");
        }
        // Without permission Android shows an empty or partial list instead of refusing.
        if (!app.canReadFiles() && d.getPath().startsWith("/storage/")) throw new Failure("EACCES", "file access is off");
        JSONArray a = new JSONArray();
        for (File f : fs) a.put(new JSONArray().put(f.getName()).put(f.isDirectory() ? "d" : f.isFile() ? "f" : "o"));
        return a;
    }

    private Failure denied(File f, String what) {
        return new Failure(!app.canReadFiles() || f.exists() ? "EACCES" : "ENOENT", what + ": " + f);
    }

    private static void remove(File f) throws Exception {
        boolean link = OsConstants.S_ISLNK(Os.lstat(f.getPath()).st_mode);
        File[] in = link ? null : f.listFiles();
        if (in != null) for (File x : in) remove(x);
        Os.remove(f.getPath());
    }

    private JSONArray volumes() throws JSONException {
        JSONArray a = new JSONArray();
        if (android.os.Build.VERSION.SDK_INT < 30) return a;
        for (StorageVolume v : app.getSystemService(StorageManager.class).getStorageVolumes()) {
            File d = v.getDirectory();
            if (d != null && !v.isPrimary()) a.put(new JSONObject().put("name", v.getDescription(app)).put("path", d.getPath()));
        }
        return a;
    }

    /** Android has a small Unix shell; Crate uses it to spot changed folders quickly. */
    private JSONObject exec(String command, long timeout) throws Exception {
        Process p = new ProcessBuilder("/system/bin/sh", "-c", command).directory(home.canRead() ? home : app.getFilesDir()).start();
        p.getOutputStream().close();
        java.util.concurrent.Future<byte[]> out = commands.submit(() -> all(p.getInputStream(), MAX_OUTPUT)), err = commands.submit(() -> all(p.getErrorStream(), MAX_OUTPUT));
        boolean done = true;
        try { if (timeout > 0) done = p.waitFor(timeout, TimeUnit.MILLISECONDS); else p.waitFor(); } finally { if (!done || Thread.interrupted()) p.destroyForcibly(); }
        return new JSONObject().put("stdout", new String(out.get(), StandardCharsets.UTF_8)).put("stderr", new String(err.get(), StandardCharsets.UTF_8))
            .put("code", done ? p.exitValue() : JSONObject.NULL).put("signal", done ? JSONObject.NULL : "SIGTERM").put("truncated", false);
    }

    /** A folder opens in Files; a sound or MIDI file opens Android's share sheet. */
    private void show(File f) throws Failure {
        if (!f.exists()) throw new Failure("ENOENT", "no such file: " + f);
        Intent i;
        if (f.isDirectory()) {
            String rel = f.getPath().startsWith(home.getPath()) ? f.getPath().substring(home.getPath().length()).replaceFirst("^/", "") : null;
            if (rel == null) throw new Failure("ENOSYS", "can't show this folder");
            i = new Intent(Intent.ACTION_VIEW).setDataAndType(DocumentsContract.buildDocumentUri("com.android.externalstorage.documents", "primary:" + rel), DocumentsContract.Document.MIME_TYPE_DIR);
        } else {
            Uri u = FileProvider.getUriForFile(app, "app.crate.android.files", f);
            int dot = f.getName().lastIndexOf('.');
            String type = MimeTypeMap.getSingleton().getMimeTypeFromExtension(f.getName().substring(dot + 1).toLowerCase(java.util.Locale.ROOT));
            Intent send = new Intent(Intent.ACTION_SEND).setType(type == null ? "application/octet-stream" : type).putExtra(Intent.EXTRA_STREAM, u).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            send.setClipData(ClipData.newRawUri(f.getName(), u));
            i = Intent.createChooser(send, f.getName());
        }
        app.runOnUiThread(() -> app.start(i));
    }

    private static byte[] all(InputStream in, int max) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        byte[] b = new byte[65536];
        for (int n; (n = in.read(b)) > 0; ) if (o.size() + n <= max) o.write(b, 0, n);
        return o.toByteArray();
    }

    // ---------- errors, named as the page expects ----------
    private Failure failure(Exception e) {
        if (e instanceof Failure) return (Failure) e;
        Throwable t = e;
        while (t != null && !(t instanceof ErrnoException)) t = t.getCause();
        if (t != null) return new Failure(OsConstants.errnoName(((ErrnoException) t).errno), e.getMessage());
        return new Failure(e instanceof JSONException || e instanceof IllegalArgumentException ? "EINVAL" : "EIO", String.valueOf(e.getMessage()));
    }

    private static JSONObject error(Failure x) {
        try { return new JSONObject().put("code", x.code).put("msg", x.getMessage()); } catch (JSONException e) { return new JSONObject(); }
    }
}
