package com.limelight.kdesk;

/**
 * Left button of the trackpad mode, like a laptop touchpad: a tap holds the button for an instant, and
 * a finger put back right then drags with it. Plain Java so it can be tested without Android.
 */
public class TapDrag {
    public static final int HOLD_MS = 250;

    public interface Mouse {
        void button(boolean down);
        void later(Runnable r, int ms);
        void forget(Runnable r);
    }

    private final Mouse mouse;
    private boolean pending; // pressed by a tap, release scheduled
    private boolean dragging;

    private final Runnable release = this::release;

    public TapDrag(Mouse mouse) {
        this.mouse = mouse;
    }

    public boolean dragging() {
        return dragging;
    }

    /** A finger was lifted without having moved */
    public void tap() {
        release();
        mouse.button(true);
        pending = true;
        mouse.later(release, HOLD_MS);
    }

    public void fingerDown() {
        if (pending) {
            mouse.forget(release);
            pending = false;
            dragging = true;
        }
    }

    public void secondFinger() {
        release();
    }

    /** Call before tap(): two quick taps then give two separate clicks */
    public void fingerUp() {
        if (dragging) {
            release();
        }
    }

    private void release() {
        if (pending || dragging) {
            mouse.forget(release);
            pending = dragging = false;
            mouse.button(false);
        }
    }
}
