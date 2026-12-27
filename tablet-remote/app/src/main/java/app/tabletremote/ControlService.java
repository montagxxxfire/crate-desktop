package app.tabletremote;

import android.accessibilityservice.AccessibilityService;
import android.accessibilityservice.GestureDescription;
import android.accessibilityservice.GestureDescription.StrokeDescription;
import android.annotation.TargetApi;
import android.graphics.Path;
import android.graphics.Point;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.text.InputType;
import android.view.KeyEvent;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.SurroundingText;

import java.util.ArrayDeque;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;

/** Does on the tablet what the phone asks: touches, Back/Home/Recents and typing. */
public final class ControlService extends AccessibilityService {
    private static final Handler MAIN = new Handler(Looper.getMainLooper());
    private static volatile ControlService on;

    static boolean isOn() { return on != null; }

    /** The fingers now on the phone's picture, each { id, x, y } with x and y from 0 to 1. */
    static void touch(float[][] points) { MAIN.post(() -> { if (on != null) on.push(points); }); }
    static void release() { touch(new float[0][]); }
    static void key(String k) { MAIN.post(() -> { if (on != null) on.press(k); }); }
    static void type(int delete, String text) { MAIN.post(() -> { if (on != null) on.write(Math.max(0, Math.min(delete, 1000)), text); }); }

    @Override protected void onServiceConnected() { on = this; tellChange(); }
    @Override public void onDestroy() { if (on == this) on = null; tellChange(); super.onDestroy(); }
    @Override public void onAccessibilityEvent(AccessibilityEvent e) { }
    @Override public void onInterrupt() { }

    private static void tellChange() {
        if (ShareService.running != null) ShareService.running.controlChanged();
        ShareService.changed.run();
    }

    // ---- Touch -------------------------------------------------------------------------------
    // The phone sends which fingers are down and where. Each state becomes a short gesture that
    // carries on from the last one, so drags, long presses and pinches happen live.

    private static final class State {
        final Map<Integer, Point> fingers = new HashMap<>();
        long time;
    }
    private static final class Finger { StrokeDescription stroke; Point at; }

    private final ArrayDeque<State> queue = new ArrayDeque<>();
    private final Map<Integer, Finger> down = new HashMap<>();
    /** Fingers whose touch Android cancelled, ignored until they lift. */
    private final Set<Integer> dead = new HashSet<>();
    private boolean busy;
    private long lastTime;

    private void push(float[][] points) {
        Point size = Screen.size(this);
        State s = new State();
        s.time = SystemClock.uptimeMillis();
        for (float[] p : points) s.fingers.put((int) p[0], new Point(clamp(p[1], size.x), clamp(p[2], size.y)));
        // When behind, skip to the newest position, but never past a finger going down or up.
        State last = queue.peekLast();
        if (last != null && last.fingers.keySet().equals(s.fingers.keySet())) queue.removeLast();
        queue.add(s);
        pump();
    }

    private static int clamp(float v, int size) { return Math.max(0, Math.min(size - 1, Math.round(v * size))); }

    private void pump() {
        while (!busy && !queue.isEmpty()) {
            State s = queue.poll();
            dead.retainAll(s.fingers.keySet());
            s.fingers.keySet().removeAll(dead);
            if (s.fingers.isEmpty() && down.isEmpty()) continue;

            long took = Math.max(8, Math.min(40, s.time - lastTime));
            lastTime = s.time;
            boolean moves = false;
            for (Map.Entry<Integer, Finger> f : down.entrySet()) {
                Point to = s.fingers.get(f.getKey());
                moves |= to != null && !to.equals(f.getValue().at);
            }
            // Android turns down a gesture that carries on from another if a new finger lands at its very
            // start, so a finger that joins others lands a millisecond in. All of them end together.
            int joins = down.isEmpty() ? 0 : 1;
            long duration = moves ? took : 1 + joins;
            GestureDescription.Builder g = new GestureDescription.Builder();
            for (Integer id : new HashSet<>(down.keySet())) {
                Finger f = down.get(id);
                Point to = s.fingers.get(id);
                g.addStroke(f.stroke = f.stroke.continueStroke(path(f.at, to == null ? f.at : to), 0, duration, to != null));
                if (to == null) down.remove(id); else f.at = to;
            }
            for (Map.Entry<Integer, Point> e : s.fingers.entrySet()) {
                if (down.containsKey(e.getKey())) continue;
                Finger f = new Finger();
                f.at = e.getValue();
                g.addStroke(f.stroke = new StrokeDescription(path(f.at, f.at), joins, duration - joins, true));
                down.put(e.getKey(), f);
            }
            busy = dispatchGesture(g.build(), new GestureResultCallback() {
                @Override public void onCompleted(GestureDescription d) { busy = false; pump(); }
                @Override public void onCancelled(GestureDescription d) { busy = false; cancelled(); pump(); }   // someone touched the tablet itself
            }, MAIN);
            if (!busy) cancelled();
        }
    }

    private void cancelled() { dead.addAll(down.keySet()); down.clear(); }

    private static Path path(Point from, Point to) {
        Path p = new Path();
        p.moveTo(from.x, from.y);
        if (!from.equals(to)) p.lineTo(to.x, to.y);
        return p;
    }

    // ---- Buttons and typing ------------------------------------------------------------------

    private void press(String k) {
        switch (k) {
            case "back": performGlobalAction(GLOBAL_ACTION_BACK); break;
            case "home": performGlobalAction(GLOBAL_ACTION_HOME); break;
            case "recents": performGlobalAction(GLOBAL_ACTION_RECENTS); break;
            default:
        }
    }

    private void write(int delete, String text) {
        if (Build.VERSION.SDK_INT >= 33 && writeAsKeyboard(delete, text)) return;
        writeIntoField(delete, text);
    }

    @TargetApi(33)
    private boolean writeAsKeyboard(int delete, String text) {
        android.accessibilityservice.InputMethod m = getInputMethod();
        android.accessibilityservice.InputMethod.AccessibilityInputConnection c = m == null ? null : m.getCurrentInputConnection();
        if (c == null) return false;
        if (delete > 0) delete(c, m.getCurrentInputEditorInfo(), delete);
        String[] lines = text.split("\n", -1);
        for (int i = 0; i < lines.length; i++) {
            if (i > 0) enter(c, m.getCurrentInputEditorInfo());
            if (!lines[i].isEmpty()) c.commitText(lines[i], 1, null);
        }
        return true;
    }

    /** Not with Backspace keys where it can be helped: those travel apart from text, and can arrive after it. */
    @TargetApi(33)
    private static void delete(android.accessibilityservice.InputMethod.AccessibilityInputConnection c, EditorInfo info, int count) {
        if (info != null && info.inputType == InputType.TYPE_NULL) {   // terminals and such take keys only
            for (int i = 0; i < count; i++) key(c, KeyEvent.KEYCODE_DEL);
            return;
        }
        SurroundingText near = c.getSurroundingText(count + 1, 0, 0);
        if (near != null) {
            int start = Math.min(near.getSelectionStart(), near.getSelectionEnd());
            if (near.getSelectionStart() != near.getSelectionEnd()) { c.commitText("", 1, null); return; }   // the selection goes
            int first = start - count;
            if (first > 0 && Character.isSurrogatePair(near.getText().charAt(first - 1), near.getText().charAt(first))) first--;   // a whole emoji
            // Selecting and replacing, because deleteSurroundingText skips a word the tablet's keyboard is still composing.
            if (near.getOffset() >= 0) {
                c.setSelection(near.getOffset() + Math.max(0, first), near.getOffset() + start);
                c.commitText("", 1, null);
                return;
            }
        }
        c.deleteSurroundingText(count, 0);
    }

    @TargetApi(33)
    private static void enter(android.accessibilityservice.InputMethod.AccessibilityInputConnection c, EditorInfo info) {
        int action = info == null ? 0 : info.imeOptions & EditorInfo.IME_MASK_ACTION;
        boolean many = info != null && ((info.inputType & InputType.TYPE_TEXT_FLAG_MULTI_LINE) != 0
                || (info.imeOptions & EditorInfo.IME_FLAG_NO_ENTER_ACTION) != 0);
        if (many) c.commitText("\n", 1, null);
        else if (action > EditorInfo.IME_ACTION_NONE) c.performEditorAction(action);   // Go, Search, Send...
        else key(c, KeyEvent.KEYCODE_ENTER);
    }

    @TargetApi(33)
    private static void key(android.accessibilityservice.InputMethod.AccessibilityInputConnection c, int code) {
        c.sendKeyEvent(new KeyEvent(KeyEvent.ACTION_DOWN, code));
        c.sendKeyEvent(new KeyEvent(KeyEvent.ACTION_UP, code));
    }

    /** Before Android 13: rewrites the field that has the cursor. */
    private void writeIntoField(int delete, String text) {
        AccessibilityNodeInfo n = findFocus(AccessibilityNodeInfo.FOCUS_INPUT);
        if (n == null || !n.isEditable()) return;
        if (text.equals("\n") && Build.VERSION.SDK_INT >= 30) {
            n.performAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_IME_ENTER.getId());
            return;
        }
        CharSequence shown = n.getText();
        String old = shown == null || n.isShowingHintText() ? "" : shown.toString();
        if (n.isPassword()) {   // Android shows only dots here, so what was typed is remembered while the length fits
            if (typedSecret.length() != old.length()) typedSecret = "";
            old = typedSecret;
        }
        int start = n.getTextSelectionStart(), end = n.getTextSelectionEnd();
        if (start < 0 || end > old.length() || start > end) start = end = old.length();
        if (delete > 0 && start == end) start = Math.max(0, start - delete);
        String now = old.substring(0, start) + text + old.substring(end);
        if (n.isPassword()) typedSecret = now;
        Bundle b = new Bundle();
        b.putCharSequence(AccessibilityNodeInfo.ACTION_ARGUMENT_SET_TEXT_CHARSEQUENCE, now);
        n.performAction(AccessibilityNodeInfo.ACTION_SET_TEXT, b);
        Bundle sel = new Bundle();
        sel.putInt(AccessibilityNodeInfo.ACTION_ARGUMENT_SELECTION_START_INT, start + text.length());
        sel.putInt(AccessibilityNodeInfo.ACTION_ARGUMENT_SELECTION_END_INT, start + text.length());
        n.performAction(AccessibilityNodeInfo.ACTION_SET_SELECTION, sel);
    }
    private String typedSecret = "";
}
