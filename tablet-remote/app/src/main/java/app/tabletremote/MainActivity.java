package app.tabletremote;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.res.ColorStateList;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.graphics.Insets;
import android.graphics.Typeface;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.GradientDrawable;
import android.media.projection.MediaProjectionConfig;
import android.media.projection.MediaProjectionManager;
import android.net.ConnectivityManager;
import android.net.LinkProperties;
import android.net.Network;
import android.net.NetworkRequest;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import com.google.zxing.BarcodeFormat;
import com.google.zxing.common.BitMatrix;
import com.google.zxing.qrcode.QRCodeWriter;

import java.util.ArrayList;
import java.util.List;

/** The tablet's only screen: start, scan, and turn on touch. */
public final class MainActivity extends Activity {
    private static final int GREEN = 0xFF5EC8A8, TEXT = 0xFFE8EDF0, SOFT = 0xFF9FAAB2, CARD = 0xFF1A2026;
    private static final int ASK_SCREEN = 1, ASK_PERMISSIONS = 2;

    private LinearLayout page;
    /** The link changes with the network. */
    private final ConnectivityManager.NetworkCallback network = new ConnectivityManager.NetworkCallback() {
        @Override public void onLinkPropertiesChanged(Network n, LinkProperties p) { page.post(MainActivity.this::draw); }
        @Override public void onLost(Network n) { page.post(MainActivity.this::draw); }
    };

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setGravity(Gravity.CENTER_HORIZONTAL);
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.addView(page);
        scroll.setOnApplyWindowInsetsListener((v, in) -> {
            if (Build.VERSION.SDK_INT >= 30) {
                Insets i = in.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                v.setPadding(i.left, i.top, i.right, i.bottom);
            } else v.setPadding(in.getSystemWindowInsetLeft(), in.getSystemWindowInsetTop(), in.getSystemWindowInsetRight(), in.getSystemWindowInsetBottom());
            return in;
        });
        setContentView(scroll);
    }

    @Override protected void onResume() {
        super.onResume();
        ShareService.changed = this::draw; draw();
        getSystemService(ConnectivityManager.class).registerNetworkCallback(new NetworkRequest.Builder().build(), network);
    }
    @Override protected void onPause() { ShareService.changed = () -> { }; getSystemService(ConnectivityManager.class).unregisterNetworkCallback(network); super.onPause(); }

    private void draw() {
        page.removeAllViews();
        int pad = dp(24);
        page.setPadding(pad, pad, pad, pad);
        text(page, "Tablet Remote", 28, TEXT, true);
        ShareService share = ShareService.running;

        LinearLayout one = card();
        if (share == null) {
            text(one, "See and control this tablet from your iPhone", 18, TEXT, true);
            text(one, "Both need to be on the same Wi-Fi. When Android asks, choose the entire screen.", 15, SOFT, false);
            button(one, "Start sharing", true, v -> start());
        } else {
            String address = Code.address(), code = Code.get(this);
            text(one, share.connected() ? "Your phone is connected" : address == null ? "Connect this tablet to Wi-Fi" : "Scan this with your iPhone's camera", 18, share.connected() ? GREEN : TEXT, true);
            if (address == null) text(one, "Use the same Wi-Fi as your iPhone. A QR code will appear here.", 15, SOFT, false);
            else {
                String link = "http://" + address + ":" + share.port() + "/";
                ImageView qr = new ImageView(this);
                BitmapDrawable squares = new BitmapDrawable(getResources(), qr(link + "#" + code));
                squares.setFilterBitmap(false);
                qr.setImageDrawable(squares);
                qr.setScaleType(ImageView.ScaleType.FIT_CENTER);
                qr.setContentDescription("QR code with the link for your phone");
                LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(dp(240), dp(240));
                p.topMargin = dp(14);
                one.addView(qr, p);
                text(one, "Or open " + link + " in Safari and enter the code", 15, SOFT, false);
                TextView c = text(one, code.substring(0, 4) + "-" + code.substring(4, 8) + "-" + code.substring(8), 22, TEXT, true);
                c.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
            }
            button(one, "Stop sharing", true, v -> stopService(new Intent(this, ShareService.class)));
            button(one, "New code (locks out old links)", false, v -> { Code.renew(this); share.kick("code"); draw(); });
        }

        LinearLayout two = card();
        boolean control = ControlService.isOn();
        text(two, control ? "Touch control is on" : "Touch control is off", 18, control ? GREEN : TEXT, true);
        if (control) text(two, "Your phone can tap, swipe and type here while sharing is on.", 15, SOFT, false);
        else {
            text(two, "Without it, your phone can only watch. Open Accessibility settings, find Tablet Remote (sometimes under Installed or Downloaded apps) and turn it on.", 15, SOFT, false);
            button(two, "Open Accessibility settings", true, v -> startActivity(new Intent(Settings.ACTION_ACCESSIBILITY_SETTINGS)));
            if (Build.VERSION.SDK_INT >= 33) {
                text(two, "If Android says it's a restricted setting: open App info, tap ⋮ at the top right, choose Allow restricted settings, then try again.", 15, SOFT, false);
                button(two, "Open App info", false, v -> startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + getPackageName()))));
            }
        }
    }

    private void start() {
        List<String> ask = new ArrayList<>();
        if (Build.VERSION.SDK_INT >= 29 && !has(Manifest.permission.RECORD_AUDIO)) ask.add(Manifest.permission.RECORD_AUDIO);
        if (Build.VERSION.SDK_INT >= 33 && !has(Manifest.permission.POST_NOTIFICATIONS)) ask.add(Manifest.permission.POST_NOTIFICATIONS);
        if (ask.isEmpty()) askForScreen(); else requestPermissions(ask.toArray(new String[0]), ASK_PERMISSIONS);
    }

    private boolean has(String p) { return checkSelfPermission(p) == PackageManager.PERMISSION_GRANTED; }

    /** Sound and the notification are optional, so sharing goes on whatever the answer. */
    @Override public void onRequestPermissionsResult(int request, String[] p, int[] r) { if (request == ASK_PERMISSIONS) askForScreen(); }

    private void askForScreen() {
        MediaProjectionManager m = getSystemService(MediaProjectionManager.class);
        // The whole screen, not a single app: touches need the picture and the screen to match.
        startActivityForResult(Build.VERSION.SDK_INT >= 34
                ? m.createScreenCaptureIntent(MediaProjectionConfig.createConfigForDefaultDisplay()) : m.createScreenCaptureIntent(), ASK_SCREEN);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        if (request == ASK_SCREEN && result == RESULT_OK && data != null)
            startForegroundService(new Intent(this, ShareService.class).putExtra(ShareService.RESULT, result).putExtra(ShareService.DATA, data));
    }

    // ---- Small view helpers ------------------------------------------------------------------

    private LinearLayout card() {
        LinearLayout c = new LinearLayout(this);
        c.setOrientation(LinearLayout.VERTICAL);
        c.setGravity(Gravity.CENTER_HORIZONTAL);
        c.setPadding(dp(24), dp(12), dp(24), dp(24));
        c.setBackground(round(CARD, 20));
        int room = getResources().getDisplayMetrics().widthPixels - dp(48);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(Math.min(room, dp(560)), LinearLayout.LayoutParams.WRAP_CONTENT);
        p.topMargin = dp(20);
        page.addView(c, p);
        return c;
    }

    private TextView text(LinearLayout in, String s, int sp, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(s);
        t.setTextSize(sp);
        t.setTextColor(color);
        t.setGravity(Gravity.CENTER);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, -2);
        p.topMargin = dp(12);
        in.addView(t, p);
        return t;
    }

    private void button(LinearLayout in, String s, boolean strong, View.OnClickListener click) {
        Button b = new Button(this);
        b.setText(s);
        b.setAllCaps(false);
        b.setTextSize(17);
        b.setTextColor(strong ? 0xFF0B1512 : TEXT);
        b.setBackground(new android.graphics.drawable.RippleDrawable(ColorStateList.valueOf(0x40FFFFFF), round(strong ? GREEN : 0xFF2A333B, 14), null));
        b.setOnClickListener(click);
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-1, dp(54));
        p.topMargin = dp(16);
        in.addView(b, p);
    }

    private GradientDrawable round(int color, int radius) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(color);
        d.setCornerRadius(dp(radius));
        return d;
    }

    private String qrText;
    private Bitmap qrImage;

    /** One pixel a square: the view scales it up. */
    private Bitmap qr(String s) {
        if (s.equals(qrText)) return qrImage;
        try {
            BitMatrix m = new QRCodeWriter().encode(s, BarcodeFormat.QR_CODE, 0, 0);
            int w = m.getWidth();
            int[] px = new int[w * w];
            for (int i = 0; i < px.length; i++) px[i] = m.get(i % w, i / w) ? Color.BLACK : Color.WHITE;
            qrImage = Bitmap.createBitmap(px, w, w, Bitmap.Config.ARGB_8888);
            qrText = s;
            return qrImage;
        } catch (Exception e) { throw new IllegalStateException(e); }
    }

    private int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }
}
