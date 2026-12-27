package app.tabletremote;

import android.content.Context;
import android.hardware.display.DisplayManager;
import android.hardware.display.VirtualDisplay;
import android.media.projection.MediaProjection;
import android.os.Handler;
import android.view.Surface;

import org.webrtc.EglBase;
import org.webrtc.SurfaceTextureHelper;
import org.webrtc.VideoSource;

/** Copies the tablet's screen into a WebRTC video source while a phone is watching. */
final class Screen implements DisplayManager.DisplayListener {
    private static final int REPEAT_MS = 200;

    private final Context context;
    private final DisplayManager displays;
    private final SurfaceTextureHelper texture;
    private final Handler handler;
    private final Surface surface;
    private final VirtualDisplay display;
    private final int maxSide;
    private int width, height;
    private boolean on;

    Screen(Context context, MediaProjection projection, EglBase.Context egl, VideoSource source, int maxSide) {
        this.context = context;
        this.maxSide = maxSide;
        displays = context.getSystemService(DisplayManager.class);
        texture = SurfaceTextureHelper.create("screen", egl);
        handler = texture.getHandler();
        measure();
        texture.setTextureSize(width, height);
        surface = new Surface(texture.getSurfaceTexture());
        // Android 14 allows one virtual display per permission, so this one lasts until sharing stops;
        // without a surface it costs nothing.
        display = projection.createVirtualDisplay("Tablet Remote", width, height,
                context.getResources().getDisplayMetrics().densityDpi, DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR, null, null, null);
        texture.startListening(frame -> source.getCapturerObserver().onFrameCaptured(frame));
        source.getCapturerObserver().onCapturerStarted(true);
        displays.registerDisplayListener(this, handler);
    }

    void setOn(boolean value) {
        handler.post(() -> {
            if (on == value) return;
            on = value;
            resize();
            display.setSurface(on ? surface : null);
            handler.removeCallbacks(repeat);
            if (on) handler.postDelayed(repeat, REPEAT_MS);
        });
    }

    /** A still screen makes no new frames, so the last one is sent again: it sharpens, and a lost one is replaced. */
    private final Runnable repeat = new Runnable() {
        @Override public void run() {
            resize();   // when the tablet turns, onDisplayChanged can come before the new size is known
            texture.forceFrame();
            handler.postDelayed(this, REPEAT_MS);
        }
    };

    @Override public void onDisplayChanged(int id) { if (id == android.view.Display.DEFAULT_DISPLAY) resize(); }
    @Override public void onDisplayAdded(int id) { }
    @Override public void onDisplayRemoved(int id) { }

    private void resize() {
        int w = width, h = height;
        measure();
        if (w == width && h == height) return;
        texture.setTextureSize(width, height);
        display.resize(width, height, context.getResources().getDisplayMetrics().densityDpi);
    }

    private void measure() {
        android.graphics.Point p = size(context);
        float scale = Math.min(1f, (float) maxSide / Math.max(p.x, p.y));
        width = Math.max(16, Math.round(p.x * scale / 16) * 16);     // video encoders want multiples of 16
        height = Math.max(16, Math.round(p.y * scale / 16) * 16);
    }

    /** The whole screen in pixels, the way it is turned now. */
    @SuppressWarnings("deprecation")
    static android.graphics.Point size(Context c) {
        android.graphics.Point p = new android.graphics.Point();
        c.getSystemService(DisplayManager.class).getDisplay(android.view.Display.DEFAULT_DISPLAY).getRealSize(p);
        return p;
    }

    void close() {
        displays.unregisterDisplayListener(this);
        handler.removeCallbacks(repeat);
        display.release();
        texture.stopListening();
        texture.dispose();
        surface.release();
    }
}
