import com.limelight.kdesk.Keys;
import com.limelight.kdesk.Launch;
import com.limelight.kdesk.RadialModel;
import com.limelight.kdesk.TapDrag;
import com.limelight.kdesk.Zoom;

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
        leftSide();
        launch();
        keys();
        typing();
        zoom();
        tapDrag();
        System.out.println("OK: " + checks + " checks");
    }

    // Items: 0 settings(1 child), 1 screens(3), 2 keyboard(2), 3 actions(7), 4 close (leaf)
    static RadialModel model() {
        RadialModel m = new RadialModel(new int[] {1, 3, 2, 7, 0});
        m.showAt(200, 800, 400, false);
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
        top.showAt(0, 800, 400, false);
        check(top.centerY > 170, "clamped away from the top, got " + top.centerY);
    }

    // Swiping from the left edge gives the same menu, mirrored
    static void leftSide() {
        RadialModel right = model(), left = model();
        left.showAt(200, 800, 400, true);
        same(27f, left.centerX, "menu is anchored on the left edge");
        for (int i = 0; i < 5; i++) {
            float[] l = left.itemPos(i), r = right.itemPos(i);
            check(Math.abs(l[0] - (800 - r[0])) < 0.5 && l[1] == r[1], "bubble " + i + " mirrored: " + Arrays.toString(l));
        }
        go(left, left.itemPos(3));
        for (int i = 0; i < 7; i++) {
            float[] c = left.childPos(i);
            check(c[0] >= 21 && c[0] <= 779 && c[0] > left.centerX, "action " + i + " fans to the right: " + Arrays.toString(c));
        }
        go(left, left.childPos(6));
        same("[3, 6]", Arrays.toString(left.picked()), "child picked from the left side");
    }

    // Tapping a card: straight to the stream, unless it would mean closing a running game
    static void launch() {
        same(7, Launch.direct(7, "Playnite", 0), "nothing running: start it");
        same(7, Launch.direct(7, "Playnite", 7), "the running app resumes without a question");
        same(9, Launch.direct(5, "Bureau", 9), "the desktop shows the PC as it is, game left running");
        same(9, Launch.direct(5, "Desktop", 9), "English name of the desktop too");
        same(0, Launch.direct(7, "Playnite", 9), "another game: ask before closing the running one");
    }

    // The phone keyboard's characters go to the PC as text, whatever the PC's layout
    static void typing() {
        check(Keys.typesText('?', true, false), "? from the phone keyboard is sent as the character itself");
        check(Keys.typesText(0xE9, true, false), "accents too");
        check(!Keys.typesText('c', true, true), "with Ctrl or Alt down it is a shortcut, not text");
        check(!Keys.typesText('c', false, false), "a physical keyboard keeps sending its keys");
        check(!Keys.typesText(0, true, false) && !Keys.typesText(10, true, false), "Enter and non-characters stay keys");
        check(!Keys.typesText(0x80000000 | '^', true, false), "dead accents are not text yet");
        Keys k = new Keys();
        check(!k.hasHeld(), "nothing held");
        k.tap(Keys.CTRL);
        check(k.hasHeld(), "Ctrl held from the special keys");

        check(Launch.isDesktop("Bureau") && Launch.isDesktop("desktop") && !Launch.isDesktop("Playnite"), "which app is the desktop");
    }

    static void zoom() {
        Zoom z = new Zoom();
        z.pinch(2, 400, 200, 800, 400);
        check(z.scale == 2 && z.x == -400 && z.y == -200, "the point between the fingers stays put: " + z.scale + " " + z.x + " " + z.y);
        z.move(100, 50, 800, 400);
        check(z.x == -300 && z.y == -150, "drag moves the picture: " + z.x + " " + z.y);
        z.move(9999, -9999, 800, 400);
        check(z.x == 0 && z.y == -400, "never past the borders: " + z.x + " " + z.y);
        z.pinch(100, 0, 0, 800, 400);
        check(z.scale == Zoom.MAX, "zoom is capped");
        z.pinch(0.01f, 400, 200, 800, 400);
        check(z.scale == 1 && z.x == 0 && z.y == 0, "pinching back restores the whole screen: " + z.scale + " " + z.x);

        // Two fingers: scrolling the PC and zooming never both react (touch slop 8)
        same(Zoom.UNDECIDED, Zoom.gesture(3, 4, 8), "a two-finger tap is neither");
        same(Zoom.DRAG, Zoom.gesture(5, 9, 8), "fingers moving together scroll, even if they drift apart a little");
        same(Zoom.DRAG, Zoom.gesture(20, 40, 8), "a long scroll is not a zoom because the spread grew");
        same(Zoom.PINCH, Zoom.gesture(17, 2, 8), "spreading the fingers zooms");
        same(Zoom.UNDECIDED, Zoom.gesture(16, 8, 8), "one finger still, the other pulling: wait one more instant");
        same(Zoom.PINCH, Zoom.gesture(24, 12, 8), "then it zooms");
    }

    /** Records what the PC receives; the pending release runs when elapse() is called */
    static class FakeMouse implements TapDrag.Mouse {
        String got = "";
        Runnable pending;

        public void button(boolean down) {
            got += down ? "down " : "up ";
        }

        public void later(Runnable r, int ms) {
            pending = r;
        }

        public void forget(Runnable r) {
            if (pending == r) {
                pending = null;
            }
        }

        void elapse() {
            if (pending != null) {
                Runnable r = pending;
                pending = null;
                r.run();
            }
        }
    }

    // Trackpad gestures, in the order the touch code calls them
    static void tapDrag() {
        FakeMouse m = new FakeMouse();
        TapDrag t = new TapDrag(m);
        t.fingerDown();
        t.fingerUp();
        t.tap();
        m.elapse();
        same("down up ", m.got, "one tap is one click");

        m = new FakeMouse();
        t = new TapDrag(m);
        t.tap();
        t.fingerDown();
        check(t.dragging(), "touching again right after a tap holds the button");
        m.elapse();
        same("down ", m.got, "the button stays down while the window is dragged");
        t.fingerUp();
        same("down up ", m.got, "lifting drops the window, without a second press (it would maximize it)");

        m = new FakeMouse();
        t = new TapDrag(m);
        t.tap();
        t.fingerDown();
        t.fingerUp();
        t.tap();
        m.elapse();
        same("down up down up ", m.got, "two quick taps are a double click");

        m = new FakeMouse();
        t = new TapDrag(m);
        t.tap();
        t.fingerDown();
        t.secondFinger();
        same("down up ", m.got, "a second finger lets go (scroll or right click)");

        m = new FakeMouse();
        t = new TapDrag(m);
        t.tap();
        m.elapse();
        t.fingerDown();
        check(!t.dragging(), "touching later only moves the pointer");
        t.fingerUp();
        same("down up ", m.got, "and presses nothing");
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
