package app.tabletremote;

import android.content.res.AssetManager;
import android.util.Log;

import org.json.JSONObject;

import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.concurrent.RejectedExecutionException;
import java.util.concurrent.SynchronousQueue;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;

/** Hands the phone its page, and swaps connection details with it. Everything after that is WebRTC. */
final class WebServer {
    interface Host {
        String code();
        /** Takes the phone's WebRTC offer and returns the tablet's answer. */
        String answer(String offer) throws Exception;
    }

    private static final int MAX_HEAD = 16 * 1024, MAX_BODY = 256 * 1024;

    final int port;
    private final ServerSocket server = new ServerSocket();
    private final AssetManager assets;
    private final Host host;
    private final ThreadPoolExecutor pool = new ThreadPoolExecutor(0, 12, 20, TimeUnit.SECONDS, new SynchronousQueue<>());
    /** Unused one-time numbers and when they were made. */
    private final Map<String, Long> nonces = new LinkedHashMap<String, Long>() {
        @Override protected boolean removeEldestEntry(Map.Entry<String, Long> e) { return size() > 200; }
    };

    WebServer(AssetManager assets, Host host) throws IOException {
        this.assets = assets;
        this.host = host;
        server.setReuseAddress(true);
        // A fixed port, so that a saved link keeps working.
        try { server.bind(new InetSocketAddress(8765)); }
        catch (IOException taken) { server.bind(new InetSocketAddress(0)); }
        port = server.getLocalPort();
        new Thread(this::listen, "web").start();
    }

    void close() {
        try { server.close(); } catch (IOException ignored) { }
        pool.shutdown();
    }

    private void listen() {
        while (!server.isClosed()) {
            try {
                Socket s = server.accept();
                try { pool.execute(() -> serve(s)); }
                catch (RejectedExecutionException busy) { s.close(); }
            } catch (IOException e) {
                if (!server.isClosed()) Log.w("Remote", "accept", e);
            }
        }
    }

    private void serve(Socket socket) {
        try (Socket s = socket) {
            s.setSoTimeout(8000);
            InputStream in = new BufferedInputStream(s.getInputStream());
            String[] head = readHead(in).split("\r\n");
            String[] request = head[0].split(" ");
            if (request.length < 2) return;
            int length = 0;
            for (String line : head)
                if (line.toLowerCase(java.util.Locale.ROOT).startsWith("content-length:")) length = Integer.parseInt(line.substring(15).trim());

            OutputStream out = s.getOutputStream();
            String path = request[1].split("\\?")[0];
            if (request[0].equals("GET") && path.equals("/")) send(out, 200, "text/html; charset=utf-8", asset("index.html"));
            else if (request[0].equals("GET") && path.equals("/icon.png")) send(out, 200, "image/png", asset("icon.png"));
            else if (request[0].equals("GET") && path.equals("/hello")) json(out, 200, new JSONObject().put("nonce", newNonce()));
            else if (request[0].equals("POST") && path.equals("/offer")) {
                if (length <= 0 || length > MAX_BODY) { json(out, 413, new JSONObject().put("error", "size")); return; }
                byte[] body = new byte[length];
                for (int n = 0; n < length; ) {
                    int r = in.read(body, n, length - n);
                    if (r < 0) return;
                    n += r;
                }
                offer(out, new JSONObject(new String(body, StandardCharsets.UTF_8)));
            } else send(out, 404, "text/plain", "Not found".getBytes(StandardCharsets.UTF_8));
        } catch (Exception e) {
            Log.w("Remote", "request: " + e);
        }
    }

    private void offer(OutputStream out, JSONObject in) throws Exception {
        String nonce = in.getString("nonce"), sdp = in.getString("sdp"), code = host.code();
        boolean fresh;
        synchronized (nonces) {
            Long made = nonces.remove(nonce);
            fresh = made != null && System.nanoTime() - made < TimeUnit.SECONDS.toNanos(30);
        }
        byte[] mine = Code.mac(code, "offer|" + nonce + "|" + sdp).getBytes(StandardCharsets.UTF_8);
        if (!fresh || !MessageDigest.isEqual(mine, in.getString("mac").getBytes(StandardCharsets.UTF_8))) {
            json(out, 403, new JSONObject().put("error", "code"));
            return;
        }
        String answer;
        try { answer = host.answer(sdp); }
        catch (Exception e) {
            Log.e("Remote", "answer", e);
            json(out, 500, new JSONObject().put("error", "failed"));
            return;
        }
        json(out, 200, new JSONObject().put("sdp", answer).put("mac", Code.mac(code, "answer|" + nonce + "|" + answer)));
    }

    private String newNonce() {
        String n = Code.random(20);
        synchronized (nonces) { nonces.put(n, System.nanoTime()); }
        return n;
    }

    private static String readHead(InputStream in) throws IOException {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        int last4 = 0;
        while (last4 != 0x0d0a0d0a) {
            int c = in.read();
            if (c < 0 || b.size() > MAX_HEAD) throw new IOException("bad request");
            b.write(c);
            last4 = last4 << 8 | c;
        }
        return b.toString("ISO-8859-1");
    }

    private byte[] asset(String name) throws IOException {
        try (InputStream in = assets.open(name)) {
            ByteArrayOutputStream b = new ByteArrayOutputStream();
            byte[] part = new byte[8192];
            for (int n; (n = in.read(part)) > 0; ) b.write(part, 0, n);
            return b.toByteArray();
        }
    }

    private static void json(OutputStream out, int status, JSONObject o) throws IOException {
        send(out, status, "application/json", o.toString().getBytes(StandardCharsets.UTF_8));
    }

    private static void send(OutputStream out, int status, String type, byte[] body) throws IOException {
        out.write(("HTTP/1.1 " + status + " -\r\nContent-Type: " + type + "\r\nContent-Length: " + body.length
                + "\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n")
                .getBytes(StandardCharsets.ISO_8859_1));
        out.write(body);
        out.flush();
    }
}
