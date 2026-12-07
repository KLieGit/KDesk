import com.limelight.kdesk.Keys;
import com.limelight.kdesk.RadialModel;

import java.util.Arrays;

/** Plain-Java checks of the KDesk logic (no Android needed): tests/run.sh */
public class KDeskTest {
    static int checks;

    static void check(boolean ok, String what) {
        checks++;
        if (!ok) {
            throw new AssertionError(what);
        }
    }

    static void same(Object expected, Object got, String what) {
        check(expected.equals(got), what + ": expected " + expected + ", got " + got);
    }

    public static void main(String[] args) {
        menu();
        keys();
        System.out.println("OK: " + checks + " checks");
    }

    // Items: 0 settings(1 child), 1 screens(3), 2 keyboard(2), 3 actions(7), 4 close (leaf)
    static RadialModel model() {
        RadialModel m = new RadialModel(new int[] {1, 3, 2, 7, 0});
        m.showAt(200, 800, 400);
        return m;
    }

    static void go(RadialModel m, float[] p) {
        m.track(p[0], p[1]);
    }

    static void menu() {
        RadialModel m = model();
        same(773f, m.centerX, "menu is anchored on the right edge");
        float[] first = m.itemPos(0), mid = m.itemPos(2), last = m.itemPos(4);
        check(Math.abs(mid[0] - (773 - 90)) < 0.5 && Math.abs(mid[1] - m.centerY) < 0.5, "middle bubble points left");
        check(first[1] < mid[1] && last[1] > mid[1], "bubbles go from top to bottom");

        same("null", String.valueOf(m.picked()), "nothing picked at the start");

        go(m, m.itemPos(4));
        same("[4, -1]", Arrays.toString(m.picked()), "a leaf is picked by releasing on it");

        m = model();
        go(m, m.itemPos(3));
        same(3, m.parent, "sliding on a parent opens its sub-menu");
        same("null", String.valueOf(m.picked()), "releasing on a parent with children does nothing");
        for (int i = 0; i < 7; i++) {
            float[] c = m.childPos(i);
            check(c[0] >= 21 && c[0] <= 779 && c[1] >= 21 && c[1] <= 379, "action " + i + " stays on screen: " + Arrays.toString(c));
        }
        go(m, m.childPos(6));
        same("[3, 6]", Arrays.toString(m.picked()), "child picked");

        go(m, new float[] {100, 100});
        same(3, m.parent, "sub-menu stays open when the finger leaves");
        same("null", String.valueOf(m.picked()), "releasing in the void does nothing");

        // Brushing a neighbour on the way to a child must not switch sub-menus
        m = model();
        go(m, m.itemPos(1));
        float[] n = m.itemPos(2);
        m.track(n[0] - 28, n[1]);
        same(1, m.parent, "a neighbour only brushed does not steal the sub-menu");
        m.track(n[0], n[1]);
        same(2, m.parent, "landing squarely on it does");

        // Near the top of the screen the whole fan is pushed back inside
        RadialModel top = new RadialModel(new int[] {0, 0, 0});
        top.showAt(0, 800, 400);
        check(top.centerY > 170, "clamped away from the top, got " + top.centerY);
    }

    static void keys() {
        same("+91 +69 -69 -91", Keys.combo(0x5B, 0x45).toString(), "Win+E");
        same("+162 +164 +160 +113 -113 -160 -164 -162", Keys.screen(1).toString(), "second screen = Ctrl+Alt+Shift+F2");

        Keys k = new Keys();
        same("+116 -116", k.tap(0x74).toString(), "F5 alone");
        same("+162", k.tap(Keys.CTRL).toString(), "Ctrl alone stays held");
        check(k.isActive(Keys.CTRL), "held Ctrl is lit");
        same("-162", k.tap(Keys.CTRL).toString(), "tapping it again releases it");
        check(!k.isActive(Keys.CTRL), "released Ctrl is unlit");

        k.toggleCombo();
        same("", k.tap(Keys.CTRL).toString(), "in + mode a modifier is only queued");
        same("", k.tap(Keys.SHIFT).toString(), "second modifier queued");
        same("Ctrl + Maj", k.queuedText(), "queued keys listed");
        same("+162 +160 +27 -27 -160 -162", k.tap(0x1B).toString(), "the next key sends all");
        check(!k.comboMode() && k.queuedText().isEmpty(), "+ turns itself off");

        k.toggleCombo();
        k.tap(Keys.ALT);
        k.tap(Keys.ALT);
        same("", k.queuedText(), "tapping a queued modifier removes it");

        k.tap(Keys.CTRL);
        k.toggleCombo();
        check(!k.comboMode() && !k.isActive(Keys.CTRL), "turning + off forgets the queue");

        k.tap(Keys.WIN);
        same("-91", k.releaseHeld().toString(), "held keys can all be released");

        // Keyboard shown: slide the video just enough to uncover its bottom
        same(0, Keys.keyboardShift(1000, 700, 200), "video already above the keyboard");
        same(200, Keys.keyboardShift(1000, 800, 400), "slide until the bottom shows");
        same(400, Keys.keyboardShift(1000, 1000, 400), "full-height video slides by the keyboard height");
        same(0, Keys.keyboardShift(1000, 1000, 0), "no keyboard, no slide");
    }
}
