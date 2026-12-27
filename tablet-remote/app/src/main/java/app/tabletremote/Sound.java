package app.tabletremote;

import android.annotation.SuppressLint;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioPlaybackCaptureConfiguration;
import android.media.AudioRecord;
import android.media.projection.MediaProjection;
import android.os.Build;
import android.util.Log;

import org.webrtc.DataChannel;

import java.nio.ByteBuffer;

/** Sends what the tablet is playing to the phone: 48 kHz stereo, 16-bit, in 20 ms pieces. */
final class Sound extends Thread {
    private static final int PIECE = 960 * 4;

    private final AudioRecord record;
    private final DataChannel channel;
    private volatile boolean on = true;

    /** Null when Android or the user doesn't allow it. */
    @SuppressLint("MissingPermission")
    static Sound start(MediaProjection projection, DataChannel channel) {
        if (Build.VERSION.SDK_INT < 29) return null;
        try {
            AudioRecord r = new AudioRecord.Builder()
                    .setAudioPlaybackCaptureConfig(new AudioPlaybackCaptureConfiguration.Builder(projection)
                            .addMatchingUsage(AudioAttributes.USAGE_MEDIA)
                            .addMatchingUsage(AudioAttributes.USAGE_GAME)
                            .addMatchingUsage(AudioAttributes.USAGE_UNKNOWN).build())
                    .setAudioFormat(new AudioFormat.Builder().setSampleRate(48000)
                            .setEncoding(AudioFormat.ENCODING_PCM_16BIT).setChannelMask(AudioFormat.CHANNEL_IN_STEREO).build())
                    .setBufferSizeInBytes(PIECE * 8).build();
            r.startRecording();
            Sound s = new Sound(r, channel);
            s.start();
            return s;
        } catch (Exception e) {
            Log.w("Remote", "sound: " + e);
            return null;
        }
    }

    private Sound(AudioRecord record, DataChannel channel) {
        super("sound");
        this.record = record;
        this.channel = channel;
    }

    @Override public void run() {
        byte[] piece = new byte[PIECE];
        while (on) {
            int n = record.read(piece, 0, PIECE);
            if (n <= 0) break;
            synchronized (this) {
                // Behind already: drop this piece, so the sound never lags the picture.
                if (on && channel.bufferedAmount() < PIECE * 6)
                    channel.send(new DataChannel.Buffer(ByteBuffer.wrap(piece, 0, n), true));
            }
        }
        record.release();
    }

    /** After this returns the channel is not touched again. */
    synchronized void end() { on = false; }
}
