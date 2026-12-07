package com.limelight.kdesk;

import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;

/**
 * Special keys of the KDesk keyboard, as Windows virtual-key codes.
 * With "+": modifiers are queued, the next other key sends them all at once.
 * Without: modifiers stay held until tapped again (e.g. Ctrl+click), other keys are sent right away.
 */
public class Keys {
    public static final int SHIFT = 0xA0, CTRL = 0xA2, ALT = 0xA4, ALTGR = 0xA5, WIN = 0x5B;
    public static final int BACKSPACE = 0x08, TAB = 0x09, ENTER = 0x0D, CAPS = 0x14, ESC = 0x1B;
    public static final int F1 = 0x70, F4 = 0x73;

    /** One key going down or up */
    public static class Event {
        public final int vk;
        public final boolean down;

        Event(int vk, boolean down) {
            this.vk = vk;
            this.down = down;
        }

        @Override
        public String toString() {
            return (down ? "+" : "-") + vk;
        }
    }

    /** A list of events that prints as "+91 +69 -69 -91" */
    public static class Sequence extends ArrayList<Event> {
        @Override
        public String toString() {
            StringBuilder s = new StringBuilder();
            for (Event e : this) {
                s.append(s.length() > 0 ? " " : "").append(e);
            }
            return s.toString();
        }
    }

    private final LinkedHashSet<Integer> held = new LinkedHashSet<>();
    private final LinkedHashSet<Integer> queued = new LinkedHashSet<>();
    private boolean comboMode;

    /** Presses all keys in order, then releases them in reverse (e.g. Ctrl+Shift+Esc) */
    public static Sequence combo(int... keys) {
        Sequence s = new Sequence();
        for (int k : keys) {
            s.add(new Event(k, true));
        }
        for (int i = keys.length - 1; i >= 0; i--) {
            s.add(new Event(keys[i], false));
        }
        return s;
    }

    /** Sunshine's built-in Ctrl+Alt+Shift+F(n) switches the streamed display (0 = first) */
    /**
     * Characters from the phone keyboard are sent as text, so the PC gets "?" or "é" whatever its
     * layout is. With Ctrl, Alt or Win down it is a shortcut and goes as a key.
     * @param unicodeChar KeyEvent.getUnicodeChar() (negative for a dead accent)
     */
    public static boolean typesText(int unicodeChar, boolean virtualKeyboard, boolean modifierDown) {
        return virtualKeyboard && !modifierDown && unicodeChar >= 32 && unicodeChar != 127;
    }

    /** A modifier is held down from the special keys panel */
    public boolean hasHeld() {
        return !held.isEmpty();
    }

    public static Sequence screen(int index) {
        return combo(CTRL, ALT, SHIFT, F1 + index);
    }

    public static boolean isModifier(int vk) {
        return vk == SHIFT || vk == CTRL || vk == ALT || vk == ALTGR || vk == WIN;
    }

    public Sequence tap(int vk) {
        Sequence s = new Sequence();
        if (comboMode && isModifier(vk)) {
            if (!queued.remove(vk)) {
                queued.add(vk);
            }
        } else if (comboMode) {
            List<Integer> keys = new ArrayList<>(queued);
            keys.add(vk);
            int[] array = new int[keys.size()];
            for (int i = 0; i < array.length; i++) {
                array[i] = keys.get(i);
            }
            comboMode = false;
            queued.clear();
            return combo(array);
        } else if (!isModifier(vk)) {
            return combo(vk);
        } else if (held.remove(vk)) {
            s.add(new Event(vk, false));
        } else {
            held.add(vk);
            s.add(new Event(vk, true));
        }
        return s;
    }

    public boolean isActive(int vk) {
        return held.contains(vk) || queued.contains(vk);
    }

    public boolean comboMode() {
        return comboMode;
    }

    public void toggleCombo() {
        comboMode = !comboMode;
        queued.clear();
    }

    public String queuedText() {
        StringBuilder s = new StringBuilder();
        for (int vk : queued) {
            String name = vk == SHIFT ? "Maj" : vk == CTRL ? "Ctrl" : vk == ALT ? "Alt" : vk == ALTGR ? "AltGr" : "Win";
            s.append(s.length() > 0 ? " + " : "").append(name);
        }
        return s.toString();
    }

    /** Releases every modifier left held */
    public Sequence releaseHeld() {
        Sequence s = new Sequence();
        for (int vk : held) {
            s.add(new Event(vk, false));
        }
        held.clear();
        return s;
    }

    /** How far to slide the video up so its bottom sits above the keyboard (pixels) */
    public static int keyboardShift(int screenHeight, int videoBottom, int keyboardHeight) {
        return Math.max(0, Math.min(keyboardHeight, videoBottom - (screenHeight - keyboardHeight)));
    }
}
