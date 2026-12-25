package app.crate.android;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.util.Log;
import android.view.View;
import android.webkit.ConsoleMessage;
import android.webkit.PermissionRequest;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.TextView;

import androidx.core.graphics.Insets;
import androidx.core.view.ViewCompat;
import androidx.core.view.WindowInsetsCompat;
import androidx.webkit.WebViewCompat;
import androidx.webkit.WebViewFeature;

import java.util.ArrayList;
import java.util.List;
import java.util.Set;

/** One screen: Crate's page in a WebView, with Host answering its calls. */
public class MainActivity extends Activity {
    static final String TAG = "Crate";
    private static final int PICK = 1, ACCESS = 2;
    private FrameLayout root;
    private WebView web;
    private Host host;
    private ValueCallback<Uri[]> picking;
    private final List<Host.Answer> askers = new ArrayList<>();

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        // Phones stay upright, where the layout is made for them; tablets turn freely.
        if (getResources().getConfiguration().smallestScreenWidthDp < 600) setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
        host = new Host(this);
        root = new FrameLayout(this);
        root.setBackgroundColor(Color.parseColor("#13111c"));
        setContentView(root);
        // Keep clear of the status bar, the navigation bar and the keyboard.
        ViewCompat.setOnApplyWindowInsetsListener(root, (v, in) -> {
            Insets i = in.getInsets(WindowInsetsCompat.Type.systemBars() | WindowInsetsCompat.Type.displayCutout() | WindowInsetsCompat.Type.ime());
            v.setPadding(i.left, i.top, i.right, i.bottom);
            return WindowInsetsCompat.CONSUMED;
        });
        androidx.core.view.WindowCompat.setDecorFitsSystemWindows(getWindow(), false);
        if (Build.VERSION.SDK_INT >= 33) getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0, this::back);
        open();
    }

    @SuppressLint("SetJavaScriptEnabled")
    private void open() {
        if (!WebViewFeature.isFeatureSupported(WebViewFeature.WEB_MESSAGE_LISTENER)) {
            TextView t = new TextView(this);
            t.setText("Crate needs a newer Android System WebView. Update it in the Play Store, then open Crate again.");
            t.setTextColor(Color.WHITE); t.setTextSize(18); t.setPadding(60, 160, 60, 60);
            root.addView(t);
            return;
        }
        // Only the debug build, which the emulator test drives.
        if ((getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0) WebView.setWebContentsDebuggingEnabled(true);
        web = new WebView(this);
        web.setBackgroundColor(Color.TRANSPARENT);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        root.addView(web, new FrameLayout.LayoutParams(-1, -1));
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setAllowFileAccess(false);
        s.setAllowContentAccess(false);
        s.setTextZoom(100);
        WebViewCompat.addWebMessageListener(web, "CrateNative", Set.of(Host.ORIGIN), (view, message, origin, mainFrame, reply) -> {
            if (mainFrame) host.handle(message.getData(), text -> runOnUiThread(() -> reply.postMessage(text)));
        });
        web.setWebViewClient(new WebViewClient() {
            @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) { return host.serve(r); }
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) {
                if (r.getUrl().toString().startsWith(Host.ORIGIN + "/")) return false;
                if ("https".equals(r.getUrl().getScheme())) start(new Intent(Intent.ACTION_VIEW, r.getUrl()));
                return true;
            }
            // Android took the page's memory back: open it again rather than close the app.
            @Override public boolean onRenderProcessGone(WebView v, RenderProcessGoneDetail d) {
                Log.w(TAG, "page process gone, crashed=" + d.didCrash());
                root.removeAllViews(); v.destroy(); open();
                return true;
            }
        });
        web.setWebChromeClient(new WebChromeClient() {
            @Override public boolean onConsoleMessage(ConsoleMessage m) {
                Log.println(m.messageLevel() == ConsoleMessage.MessageLevel.ERROR ? Log.ERROR : Log.INFO, TAG, m.message() + " (" + m.sourceId() + ":" + m.lineNumber() + ")");
                return true;
            }
            @Override public void onPermissionRequest(PermissionRequest r) {
                // MIDI keyboards; the page asks for nothing else.
                boolean midi = Host.ORIGIN.equals(r.getOrigin().toString().replaceAll("/$", "")) && r.getResources().length == 1 && PermissionRequest.RESOURCE_MIDI_SYSEX.equals(r.getResources()[0]);
                if (midi) r.grant(r.getResources()); else r.deny();
            }
            @Override public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> cb, FileChooserParams p) {
                if (picking != null) picking.onReceiveValue(null);
                picking = cb;
                Intent i = new Intent(Intent.ACTION_GET_CONTENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*").putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
                try { startActivityForResult(i, PICK); } catch (ActivityNotFoundException e) { picking = null; return false; }
                return true;
            }
        });
        web.loadUrl(Host.ORIGIN + "/crate.html");
    }

    boolean start(Intent i) {
        try { startActivity(i); return true; } catch (ActivityNotFoundException | SecurityException e) { Log.w(TAG, "can't open", e); return false; }
    }

    void color(int c) { root.setBackgroundColor(c); }

    // ---------- file access ----------
    boolean canReadFiles() {
        if (Build.VERSION.SDK_INT >= 30) return Environment.isExternalStorageManager();
        return checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED;
    }

    void askForFiles(Host.Answer done) {
        if (canReadFiles()) { done.ok(true); return; }
        askers.add(done);
        if (Build.VERSION.SDK_INT < 30) { requestPermissions(new String[]{Manifest.permission.READ_EXTERNAL_STORAGE, Manifest.permission.WRITE_EXTERNAL_STORAGE}, ACCESS); return; }
        try {
            startActivityForResult(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:" + getPackageName())), ACCESS);
        } catch (ActivityNotFoundException e) {
            try { startActivityForResult(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION), ACCESS); } catch (ActivityNotFoundException e2) { answerAskers(); }
        }
    }

    private void answerAskers() {
        boolean ok = canReadFiles();
        for (Host.Answer a : askers) a.ok(ok);
        askers.clear();
    }

    @Override public void onRequestPermissionsResult(int code, String[] names, int[] results) { answerAskers(); }

    @Override protected void onActivityResult(int code, int result, Intent data) {
        if (code == ACCESS) { answerAskers(); return; }
        if (code != PICK || picking == null) return;
        Uri[] out = null;
        if (result == RESULT_OK && data != null) {
            ClipData c = data.getClipData();
            if (c != null) { out = new Uri[c.getItemCount()]; for (int i = 0; i < out.length; i++) out[i] = c.getItemAt(i).getUri(); }
            else if (data.getData() != null) out = new Uri[]{data.getData()};
        }
        picking.onReceiveValue(out);
        picking = null;
    }

    // ---------- back ----------
    private void back() {
        if (web == null) { finish(); return; }
        web.evaluateJavascript("window.crateBack ? crateBack() : false", r -> { if (!"true".equals(r)) moveTaskToBack(true); });
    }

    @SuppressLint("GestureBackNavigation") @SuppressWarnings("deprecation")
    @Override public void onBackPressed() { back(); }

    @Override protected void onDestroy() {
        host.close();
        if (web != null) { root.removeAllViews(); web.destroy(); }
        super.onDestroy();
    }
}
