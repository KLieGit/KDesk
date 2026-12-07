package com.limelight.kdesk;

/**
 * Pinch zoom of the video, as a scale around the view's top-left corner plus a translation.
 * Plain Java so it can be tested without Android.
 */
public class Zoom {
    public static final float MAX = 5;

    public float scale = 1, x, y;

    /**
     * @param factor how much the fingers spread since the last call
     * @param focusX middle of the fingers, relative to the unzoomed view's left edge
     * @param width  size of the unzoomed view
     */
    public void pinch(float factor, float focusX, float focusY, float width, float height) {
        float next = Math.max(1, Math.min(MAX, scale * factor));
        float ratio = next / scale;
        scale = next;
        x = focusX - (focusX - x) * ratio;
        y = focusY - (focusY - y) * ratio;
        move(0, 0, width, height);
    }

    /** Drags the zoomed picture; it never uncovers a border */
    public void move(float dx, float dy, float width, float height) {
        x = Math.max(width * (1 - scale), Math.min(0, x + dx));
        y = Math.max(height * (1 - scale), Math.min(0, y + dy));
    }

    public void reset() {
        scale = 1;
        x = 0;
        y = 0;
    }
}
