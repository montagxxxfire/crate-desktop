package app.tabletremote;

import android.content.Context;
import android.content.SharedPreferences;

import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.NetworkInterface;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.SecureRandom;
import java.util.Collections;

import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;

/**
 * The secret that lets a phone in. It is shown on the tablet only (in the QR code's #fragment, which
 * browsers never send), and each side proves that it has it with an HMAC over the connection details.
 */
final class Code {
    private static final String LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    private static final SecureRandom RANDOM = new SecureRandom();

    static String get(Context c) {
        String code = prefs(c).getString("code", null);
        return code != null ? code : renew(c);
    }

    static String renew(Context c) {
        String code = random(12);
        prefs(c).edit().putString("code", code).apply();
        return code;
    }

    static String random(int length) {
        StringBuilder s = new StringBuilder();
        while (s.length() < length) s.append(LETTERS.charAt(RANDOM.nextInt(LETTERS.length())));
        return s.toString();
    }

    static String mac(String code, String message) throws GeneralSecurityException {
        Mac mac = Mac.getInstance("HmacSHA256");
        mac.init(new SecretKeySpec(code.getBytes(StandardCharsets.UTF_8), "HmacSHA256"));
        StringBuilder hex = new StringBuilder();
        for (byte b : mac.doFinal(message.getBytes(StandardCharsets.UTF_8))) hex.append(String.format("%02x", b & 0xff));
        return hex.toString();
    }

    /** This tablet's address on the local network, Wi-Fi first; null when there is none. */
    static String address() {
        String other = null;
        try {
            for (NetworkInterface n : Collections.list(NetworkInterface.getNetworkInterfaces())) {
                if (!n.isUp() || n.isLoopback()) continue;
                String name = n.getName();
                if (name.startsWith("rmnet") || name.startsWith("ccmni") || name.startsWith("dummy")) continue;   // mobile data
                for (InetAddress a : Collections.list(n.getInetAddresses())) {
                    if (!(a instanceof Inet4Address) || a.isLinkLocalAddress()) continue;
                    if (name.startsWith("wlan") || name.startsWith("ap") || name.startsWith("swlan")) return a.getHostAddress();
                    if (other == null) other = a.getHostAddress();
                }
            }
        } catch (Exception ignored) { }
        return other;
    }

    private static SharedPreferences prefs(Context c) { return c.getSharedPreferences("remote", Context.MODE_PRIVATE); }

    private Code() { }
}
