package app.tabletremote;

import android.media.projection.MediaProjection;
import android.os.Handler;
import android.util.Log;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;
import org.webrtc.DataChannel;
import org.webrtc.IceCandidate;
import org.webrtc.MediaConstraints;
import org.webrtc.MediaStream;
import org.webrtc.PeerConnection;
import org.webrtc.PeerConnectionFactory;
import org.webrtc.RtpParameters;
import org.webrtc.RtpSender;
import org.webrtc.SdpObserver;
import org.webrtc.SessionDescription;
import org.webrtc.VideoTrack;

import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.Collections;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/**
 * One phone's connection. WebRTC's own threads must never wait for this object's lock, because its
 * holder may be waiting for them: callbacks hand anything that needs the lock to "work".
 */
final class Session implements PeerConnection.Observer {
    interface Listener { void changed(Session s, boolean connected, boolean over); }

    private final Listener listener;
    private final MediaProjection projection;
    private final Handler work;
    private final CountDownLatch gathered = new CountDownLatch(1);
    private final PeerConnection peer;
    private volatile DataChannel input, audio;
    private Sound sound;
    private boolean closed;

    Session(PeerConnectionFactory factory, VideoTrack track, MediaProjection projection, int fps, Handler work, Listener listener) {
        this.listener = listener;
        this.projection = projection;
        this.work = work;
        PeerConnection.RTCConfiguration config = new PeerConnection.RTCConfiguration(Collections.emptyList());   // local network only: no outside servers
        config.sdpSemantics = PeerConnection.SdpSemantics.UNIFIED_PLAN;
        config.bundlePolicy = PeerConnection.BundlePolicy.MAXBUNDLE;
        peer = factory.createPeerConnection(config, this);
        if (peer == null) throw new IllegalStateException("no peer connection");
        RtpSender sender = peer.addTrack(track, Collections.singletonList("screen"));
        RtpParameters p = sender.getParameters();
        p.degradationPreference = RtpParameters.DegradationPreference.MAINTAIN_RESOLUTION;   // text stays readable
        for (RtpParameters.Encoding e : p.encodings) { e.maxBitrateBps = 12_000_000; e.maxFramerate = fps; }
        sender.setParameters(p);
        peer.setBitrate(300_000, 4_000_000, 12_000_000);
    }

    String answer(String offer) throws Exception {
        Sdp remote = new Sdp();
        peer.setRemoteDescription(remote, new SessionDescription(SessionDescription.Type.OFFER, offer));
        remote.get(5, TimeUnit.SECONDS);
        Sdp made = new Sdp();
        peer.createAnswer(made, new MediaConstraints());
        SessionDescription answer = made.get(5, TimeUnit.SECONDS);
        Sdp local = new Sdp();
        peer.setLocalDescription(local, answer);
        local.get(5, TimeUnit.SECONDS);
        gathered.await(2, TimeUnit.SECONDS);
        return peer.getLocalDescription().description;
    }

    synchronized void tell(String key, Object value) {
        if (closed || input == null || input.state() != DataChannel.State.OPEN) return;
        try {
            byte[] b = new JSONObject().put(key, value).toString().getBytes(StandardCharsets.UTF_8);
            input.send(new DataChannel.Buffer(ByteBuffer.wrap(b), false));
        } catch (JSONException ignored) { }
    }

    /** Not to be called from a WebRTC callback. */
    void close() {
        synchronized (this) {
            if (closed) return;
            closed = true;
            if (sound != null) sound.end();
        }
        ControlService.release();
        for (DataChannel c : new DataChannel[] { input, audio }) if (c != null) { c.unregisterObserver(); c.dispose(); }
        peer.dispose();
    }

    private synchronized void setSound(boolean on) {
        if (closed) return;
        if (sound != null) { sound.end(); sound = null; }
        if (on && audio != null) {
            sound = Sound.start(projection, audio);
            if (sound == null) tell("noSound", true);
        }
    }

    private void message(String text) {
        try {
            JSONObject m = new JSONObject(text);
            switch (m.getString("t")) {
                case "audio": { boolean on = m.getBoolean("on"); work.post(() -> setSound(on)); return; }
                case "touch": {
                    JSONArray a = m.getJSONArray("p");
                    float[][] points = new float[Math.min(a.length(), 10)][];
                    for (int i = 0; i < points.length; i++) {
                        JSONArray p = a.getJSONArray(i);
                        points[i] = new float[] { p.getInt(0), (float) p.getDouble(1), (float) p.getDouble(2) };
                    }
                    ControlService.touch(points);
                    return;
                }
                case "key": ControlService.key(m.getString("k")); return;
                case "text": ControlService.type(m.optInt("del"), m.optString("s")); return;
                default:
            }
        } catch (JSONException e) { Log.w("Remote", "message: " + e); }
    }

    @Override public void onDataChannel(DataChannel c) {
        boolean isInput = c.label().equals("input");
        if (isInput) input = c; else audio = c;
        c.registerObserver(new DataChannel.Observer() {
            @Override public void onBufferedAmountChange(long previous) { }
            @Override public void onStateChange() { if (isInput) hello(); }
            @Override public void onMessage(DataChannel.Buffer b) {
                if (!isInput || b.binary) return;
                byte[] data = new byte[b.data.remaining()];
                b.data.get(data);
                message(new String(data, StandardCharsets.UTF_8));
            }
        });
        if (isInput) hello();
    }

    private void hello() { work.post(() -> tell("control", ControlService.isOn())); }

    @Override public void onConnectionChange(PeerConnection.PeerConnectionState s) {
        if (s == PeerConnection.PeerConnectionState.CONNECTED) listener.changed(this, true, false);
        else if (s == PeerConnection.PeerConnectionState.DISCONNECTED) { ControlService.release(); listener.changed(this, false, false); }
        else if (s == PeerConnection.PeerConnectionState.FAILED || s == PeerConnection.PeerConnectionState.CLOSED) listener.changed(this, false, true);
    }

    @Override public void onIceGatheringChange(PeerConnection.IceGatheringState s) {
        if (s == PeerConnection.IceGatheringState.COMPLETE) gathered.countDown();
    }

    @Override public void onSignalingChange(PeerConnection.SignalingState s) { }
    @Override public void onIceConnectionChange(PeerConnection.IceConnectionState s) { }
    @Override public void onIceConnectionReceivingChange(boolean b) { }
    @Override public void onIceCandidate(IceCandidate c) { }
    @Override public void onIceCandidatesRemoved(IceCandidate[] c) { }
    @Override public void onAddStream(MediaStream s) { }
    @Override public void onRemoveStream(MediaStream s) { }
    @Override public void onRenegotiationNeeded() { }

    private static final class Sdp extends CompletableFuture<SessionDescription> implements SdpObserver {
        @Override public void onCreateSuccess(SessionDescription d) { complete(d); }
        @Override public void onSetSuccess() { complete(null); }
        @Override public void onCreateFailure(String e) { completeExceptionally(new IllegalStateException(e)); }
        @Override public void onSetFailure(String e) { completeExceptionally(new IllegalStateException(e)); }
    }
}
