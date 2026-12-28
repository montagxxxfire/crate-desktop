package app.crate.android;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Process;
import android.os.storage.StorageManager;
import android.os.storage.StorageVolume;
import android.provider.DocumentsContract;
import android.util.Log;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.webkit.MimeTypeMap;
import android.widget.FrameLayout;
import android.widget.Toast;

import androidx.core.content.FileProvider;
import androidx.core.graphics.Insets;
import androidx.core.view.ViewCompat;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsCompat;
import androidx.core.view.WindowInsetsControllerCompat;

import com.rmsl.juce.Java;

import java.io.File;
import java.util.ArrayList;
import java.util.List;

/**
 * The PocketKit plug-in itself (android/pocketkit), full screen. It has a process of its own,
 * so its sound and memory never get in the way of Crate's page.
 */
public class PocketKitActivity extends Activity {
    static final String FOLDERS = "folders";
    private static final String TAG = "PocketKit";
    private FrameLayout root, stage;   // the whole screen, and the part of it clear of the camera cutout
    private boolean opened;

    private native void nativeOpen(View view, float density, String stateFile, String[] places, String[] folders);
    private native void nativeSize(int w, int h);
    private native void nativeTouch(int id, int phase, float x, float y, long time);
    private native void nativeSound(boolean on);
    private native void nativeSave();
    private native boolean nativeBack();
    private native String nativeState();
    private static native void nativeEnv(String dir);

    @Override protected void onCreate(Bundle state) {
        Java.initialiseJUCE(getApplicationContext());   // first, so it sees this activity start
        super.onCreate(null);
        // The window is wide: phones turn sideways, tablets turn freely.
        if (getResources().getConfiguration().smallestScreenWidthDp < 600) setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
        root = new Fingers();
        root.setBackgroundColor(0xff13111c);
        stage = new FrameLayout(this);
        root.addView(stage, new FrameLayout.LayoutParams(-1, -1));
        setContentView(root);
        WindowCompat.setDecorFitsSystemWindows(getWindow(), false);
        if (Build.VERSION.SDK_INT >= 28) getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        fullScreen();
        if (Build.VERSION.SDK_INT >= 33) getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0, this::back);
    }

    private void fullScreen() {
        WindowInsetsControllerCompat c = WindowCompat.getInsetsController(getWindow(), getWindow().getDecorView());
        c.setSystemBarsBehavior(WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
        c.hide(WindowInsetsCompat.Type.systemBars());
    }

    /** Passes every finger to Shell.h, and keeps PocketKit's view as big as the screen minus the camera cutout. */
    private final class Fingers extends FrameLayout {
        Fingers() { super(PocketKitActivity.this); }
        @Override public boolean dispatchTouchEvent(MotionEvent e) {
            if (!opened) return true;
            int a = e.getActionMasked(), i = e.getActionIndex();
            long now = System.currentTimeMillis();
            switch (a) {
                case MotionEvent.ACTION_DOWN: case MotionEvent.ACTION_POINTER_DOWN: send(e, i, 0, now); break;
                case MotionEvent.ACTION_MOVE: for (int k = 0; k < e.getPointerCount(); k++) send(e, k, 1, now); break;
                case MotionEvent.ACTION_UP: case MotionEvent.ACTION_POINTER_UP: send(e, i, 2, now); break;
                case MotionEvent.ACTION_CANCEL: for (int k = 0; k < e.getPointerCount(); k++) send(e, k, 3, now); break;
                default: break;
            }
            return true;
        }
        private void send(MotionEvent e, int i, int phase, long now) { nativeTouch(e.getPointerId(i), phase, e.getX(i) - at().leftMargin, e.getY(i) - at().topMargin, now); }
        @Override protected void onSizeChanged(int w, int h, int ow, int oh) { super.onSizeChanged(w, h, ow, oh); post(PocketKitActivity.this::fit); }
    }

    private FrameLayout.LayoutParams at() { return (FrameLayout.LayoutParams) stage.getLayoutParams(); }

    private void fit() {
        WindowInsetsCompat in = ViewCompat.getRootWindowInsets(root);
        Insets i = in == null ? Insets.NONE : in.getInsets(WindowInsetsCompat.Type.displayCutout());
        // JUCE puts its view at 0, 0 of whatever holds it, whatever the padding, so the holder itself moves.
        FrameLayout.LayoutParams p = at();
        if (p.leftMargin != i.left || p.topMargin != i.top || p.rightMargin != i.right || p.bottomMargin != i.bottom) { p.setMargins(i.left, i.top, i.right, i.bottom); stage.setLayoutParams(p); }
        int w = root.getWidth() - i.left - i.right, h = root.getHeight() - i.top - i.bottom;
        if (opened && w > 0 && h > 0) nativeSize(w, h);
    }

    @Override protected void onStart() {
        super.onStart();
        if (!opened) {
            // Without file access PocketKit still works; what it saves stays inside the app.
            boolean files = Build.VERSION.SDK_INT >= 30 ? Environment.isExternalStorageManager() : checkSelfPermission(android.Manifest.permission.WRITE_EXTERNAL_STORAGE) == android.content.pm.PackageManager.PERMISSION_GRANTED;
            if (!files) nativeEnv(getFilesDir().getPath() + "/PocketKit");
            String[] known = getIntent().getStringArrayExtra(FOLDERS);
            nativeOpen(stage, getResources().getDisplayMetrics().density, new File(getFilesDir(), "pocketkit.state").getPath(), places(files), known == null ? new String[0] : known);
            opened = true;
            root.post(this::fit);
            if ((getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0) report();
        }
        nativeSound(true);
    }

    private String[] places(boolean files) {
        List<String> a = new ArrayList<>();
        if (!files) { a.add(getFilesDir().getPath()); return a.toArray(new String[0]); }
        a.add(Environment.getExternalStorageDirectory().getPath());
        a.add(Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_MUSIC).getPath());
        a.add(Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS).getPath());
        if (Build.VERSION.SDK_INT >= 30) for (StorageVolume v : getSystemService(StorageManager.class).getStorageVolumes()) if (v.getDirectory() != null && !v.isPrimary()) a.add(v.getDirectory().getPath());
        return a.toArray(new String[0]);
    }

    @Override public void onWindowFocusChanged(boolean has) { super.onWindowFocusChanged(has); if (has) fullScreen(); }
    @Override protected void onPause() { super.onPause(); if (opened) nativeSave(); }
    @Override protected void onStop() { super.onStop(); if (opened) nativeSound(false); }
    @Override protected void onDestroy() {
        opened = false;
        super.onDestroy();
        // Its own process, saved in onPause and silent since onStop. Taking JUCE apart here
        // instead would crash: it asks for the activity's window, which it has let go of.
        Process.killProcess(Process.myPid());
    }

    private void back() { if (!opened || !nativeBack()) finish(); }
    @SuppressLint("GestureBackNavigation") @SuppressWarnings("deprecation")
    @Override public void onBackPressed() { back(); }

    // ---------- called from Jni.cpp ----------
    @SuppressWarnings("unused") void leave() { finish(); }

    /** One file or several go to Android's share sheet; a folder opens in Files. */
    @SuppressWarnings("unused") void share(String[] paths) {
        try { send(paths); }   // an exception must not go back into the C++ that called
        catch (RuntimeException e) { Log.e(TAG, "can't share", e); Toast.makeText(this, "Couldn't share that. Use Export instead.", Toast.LENGTH_LONG).show(); }
    }
    private void send(String[] paths) {
        ArrayList<Uri> uris = new ArrayList<>();
        String type = null;
        for (String p : paths) {
            File f = new File(p);
            if (f.isDirectory()) { showFolder(f); return; }
            if (!f.isFile()) continue;
            uris.add(FileProvider.getUriForFile(this, "app.crate.android.files", f));
            String ext = f.getName().substring(f.getName().lastIndexOf('.') + 1).toLowerCase(java.util.Locale.ROOT), t = MimeTypeMap.getSingleton().getMimeTypeFromExtension(ext);
            if (t == null) t = "application/octet-stream";
            type = type == null || type.equals(t) ? t : "*/*";
        }
        if (uris.isEmpty()) return;
        Intent i = uris.size() == 1 ? new Intent(Intent.ACTION_SEND).putExtra(Intent.EXTRA_STREAM, uris.get(0)) : new Intent(Intent.ACTION_SEND_MULTIPLE).putParcelableArrayListExtra(Intent.EXTRA_STREAM, uris);
        ClipData c = ClipData.newRawUri("PocketKit", uris.get(0));
        for (int k = 1; k < uris.size(); k++) c.addItem(new ClipData.Item(uris.get(k)));
        i.setType(type).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION).setClipData(c);
        startActivity(Intent.createChooser(i, uris.size() == 1 ? new File(paths[0]).getName() : uris.size() + " files"));
    }

    private void showFolder(File f) {
        String home = Environment.getExternalStorageDirectory().getPath() + "/";
        if (f.getPath().startsWith(home)) try {
            startActivity(new Intent(Intent.ACTION_VIEW).setDataAndType(DocumentsContract.buildDocumentUri("com.android.externalstorage.documents", "primary:" + f.getPath().substring(home.length())), DocumentsContract.Document.MIME_TYPE_DIR));
            return;
        } catch (ActivityNotFoundException | SecurityException e) { Log.w(TAG, "can't show folder", e); }
        Toast.makeText(this, "Saved in " + f.getPath(), Toast.LENGTH_LONG).show();
    }

    /** Only the debug build: the emulator test reads this from the log. */
    private void report() { if (opened) { Log.i(TAG, "STATE " + nativeState()); Log.i(TAG, "LEFT " + at().leftMargin); root.postDelayed(this::report, 700); } }
}
