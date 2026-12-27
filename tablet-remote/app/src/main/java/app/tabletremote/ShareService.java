package app.tabletremote;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.media.projection.MediaProjection;
import android.media.projection.MediaProjectionManager;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.os.Looper;
import android.os.PowerManager;
import android.util.Log;
import android.widget.Toast;

import org.webrtc.DefaultVideoDecoderFactory;
import org.webrtc.DefaultVideoEncoderFactory;
import org.webrtc.EglBase;
import org.webrtc.HardwareVideoEncoderFactory;
import org.webrtc.PeerConnectionFactory;
import org.webrtc.VideoCodecInfo;
import org.webrtc.VideoSource;
import org.webrtc.VideoTrack;

/** Shares the screen, from "Start" until "Stop". Phones can come and go in between. */
public final class ShareService extends Service implements WebServer.Host, Session.Listener {
    static final String STOP = "stop", RESULT = "result", DATA = "data";

    /** For the app's own screen (main thread only). */
    static ShareService running;
    static Runnable changed = () -> { };

    private final Handler main = new Handler(Looper.getMainLooper());
    private HandlerThread workThread;
    private Handler work;
    private MediaProjection projection;
    private EglBase egl;
    private PeerConnectionFactory factory;
    private VideoSource source;
    private VideoTrack track;
    private Screen screen;
    private WebServer web;
    private Session session;          // guarded by "this"
    private boolean stopping;         // guarded by "this"
    private volatile boolean connected;
    private int fps;
    private PowerManager.WakeLock wake;
    private WifiManager.WifiLock wifi;

    int port() { return web.port; }
    boolean connected() { return connected; }

    @Override public IBinder onBind(Intent i) { return null; }

    @Override public int onStartCommand(Intent intent, int flags, int id) {
        if (intent == null || STOP.equals(intent.getAction())) { stopSelf(); return START_NOT_STICKY; }
        if (projection != null) return START_NOT_STICKY;
        if (Build.VERSION.SDK_INT >= 29) startForeground(1, notification(), ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION);
        else startForeground(1, notification());
        try { begin(intent); }
        catch (Exception e) {
            Log.e("Remote", "start", e);
            Toast.makeText(this, "Couldn't start sharing: " + e.getMessage(), Toast.LENGTH_LONG).show();
            stopSelf();
        }
        return START_NOT_STICKY;
    }

    @SuppressWarnings("deprecation")
    private void begin(Intent intent) throws Exception {
        workThread = new HandlerThread("work");
        workThread.start();
        work = new Handler(workThread.getLooper());
        projection = getSystemService(MediaProjectionManager.class)
                .getMediaProjection(intent.getIntExtra(RESULT, 0), (Intent) intent.getParcelableExtra(DATA));
        projection.registerCallback(new MediaProjection.Callback() {
            @Override public void onStop() { stopSelf(); }   // the user, or the lock screen on newer Androids
        }, main);

        PeerConnectionFactory.initialize(PeerConnectionFactory.InitializationOptions.builder(getApplicationContext()).createInitializationOptions());
        egl = EglBase.create();
        // Without a hardware H.264 encoder that WebRTC trusts, the processor does the work: ask less of it.
        boolean hardware = false;
        for (VideoCodecInfo c : new HardwareVideoEncoderFactory(egl.getEglBaseContext(), false, false).getSupportedCodecs())
            hardware |= c.name.equals("H264");
        fps = hardware ? 60 : 30;
        factory = PeerConnectionFactory.builder()
                .setVideoEncoderFactory(new DefaultVideoEncoderFactory(egl.getEglBaseContext(), false, false))
                .setVideoDecoderFactory(new DefaultVideoDecoderFactory(egl.getEglBaseContext())).createPeerConnectionFactory();
        source = factory.createVideoSource(true);
        track = factory.createVideoTrack("screen", source);
        screen = new Screen(this, projection, egl.getEglBaseContext(), source, hardware ? 1920 : 1280);

        // While a phone is connected: the tablet's screen wakes and stays on (dimmed), and Wi-Fi doesn't doze.
        wake = getSystemService(PowerManager.class).newWakeLock(
                PowerManager.SCREEN_DIM_WAKE_LOCK | PowerManager.ACQUIRE_CAUSES_WAKEUP, "remote:screen");
        wake.setReferenceCounted(false);
        wifi = ((WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE)).createWifiLock(
                Build.VERSION.SDK_INT >= 29 ? WifiManager.WIFI_MODE_FULL_LOW_LATENCY : WifiManager.WIFI_MODE_FULL_HIGH_PERF, "remote:wifi");
        wifi.setReferenceCounted(false);
        web = new WebServer(getAssets(), this);
        running = this;
        changed.run();
    }

    @Override public String code() { return Code.get(this); }

    /** Called on a web thread, once the phone has proved that it has the code. */
    @Override public synchronized String answer(String offer) throws Exception {
        if (stopping) throw new IllegalStateException("stopping");
        end("replaced");
        screen.setOn(true);
        Session s = new Session(factory, track, projection, fps, work, this);
        session = s;
        try { return s.answer(offer); }
        catch (Exception e) { end(null); throw e; }
        finally {
            // A phone that never gets through must not keep the screen copying.
            work.postDelayed(() -> { synchronized (this) { if (session == s && !connected) end(null); } }, 20_000);
        }
    }

    /** Ends the current phone's connection, telling it why. */
    private synchronized void end(String why) {
        Session s = session;
        if (s == null) return;
        session = null;
        if (why != null) {
            s.tell("bye", why);
            try { Thread.sleep(80); } catch (InterruptedException ignored) { }   // let it out
        }
        s.close();
        screen.setOn(false);
        setConnected(false);
    }

    void kick(String why) { work.post(() -> end(why)); }

    void controlChanged() {
        work.post(() -> { synchronized (this) { if (session != null) session.tell("control", ControlService.isOn()); } });
    }

    @Override public void changed(Session s, boolean on, boolean over) {
        work.post(() -> {
            synchronized (this) {
                if (session != s) return;
                if (over) end(null); else setConnected(on);
            }
        });
    }

    private void setConnected(boolean on) {
        if (connected == on) return;
        connected = on;
        if (on) { wake.acquire(12 * 60 * 60 * 1000L); wifi.acquire(); } else { wake.release(); wifi.release(); }
        main.post(() -> {
            if (running != this) return;
            getSystemService(NotificationManager.class).notify(1, notification());
            changed.run();
        });
    }

    private Notification notification() {
        NotificationManager m = getSystemService(NotificationManager.class);
        m.createNotificationChannel(new NotificationChannel("share", "Screen sharing", NotificationManager.IMPORTANCE_LOW));
        PendingIntent open = PendingIntent.getActivity(this, 0, new Intent(this, MainActivity.class), PendingIntent.FLAG_IMMUTABLE);
        PendingIntent stop = PendingIntent.getService(this, 1, new Intent(this, ShareService.class).setAction(STOP), PendingIntent.FLAG_IMMUTABLE);
        return new Notification.Builder(this, "share").setSmallIcon(R.drawable.ic_fg).setOngoing(true)
                .setContentTitle(connected ? "Your phone is connected" : "Ready for your phone")
                .setContentText("Tablet Remote is sharing this screen").setContentIntent(open)
                .addAction(new Notification.Action.Builder(null, "Stop", stop).build()).build();
    }

    @Override public void onDestroy() {
        running = null;
        changed.run();
        if (web != null) web.close();
        if (work != null) work.post(() -> {
            synchronized (this) {
                stopping = true;
                end("stopped");
                if (screen != null) screen.close();
                if (track != null) track.dispose();
                if (source != null) source.dispose();
                if (factory != null) factory.dispose();
                if (egl != null) egl.release();
                if (projection != null) projection.stop();
            }
            workThread.quitSafely();
        });
        super.onDestroy();
    }
}
