package com.limelight.kdesk;

/**
 * Geometry and finger tracking of the AnyDesk-style radial menu opened from either side edge:
 * keep the finger down, slide onto a bubble (its sub-menu opens), release to pick it.
 * All lengths are in dp. Plain Java so it can be tested without Android.
 */
public class RadialModel {
    public static final float BUBBLE = 42;
    private static final float RING = 90;
    private static final float SUB_RING = 156;
    private static final float MAX_ANGLE = (float) Math.toRadians(70);

    private final int[] childCounts;
    public float centerX, centerY;
    private int fan = -1; // which way the bubbles spread: -1 leftwards (right edge), 1 rightwards
    /** Item whose sub-menu is open, or highlighted leaf; -1 if none */
    public int parent = -1;
    /** Highlighted sub-item, or -1 */
    public int child = -1;
    private boolean onParent;

    /** @param childCounts number of sub-items of each item, 0 for a leaf */
    public RadialModel(int[] childCounts) {
        this.childCounts = childCounts.clone();
    }

    public void showAt(float y, float width, float height, boolean leftSide) {
        float margin = SUB_RING * (float) Math.sin(MAX_ANGLE) + BUBBLE / 2 + 4;
        centerX = leftSide ? 27 : width - 27;
        fan = leftSide ? 1 : -1;
        centerY = Math.min(Math.max(y, margin), height - margin);
    }

    private float angle(int i) {
        int n = childCounts.length;
        return n > 1 ? (i - (n - 1) / 2f) / ((n - 1) / 2f) * MAX_ANGLE : 0;
    }

    private float[] at(float angle, float radius) {
        return new float[] {
                centerX + fan * radius * (float) Math.cos(angle),
                centerY + radius * (float) Math.sin(angle)
        };
    }

    public float[] itemPos(int i) {
        return at(angle(i), RING);
    }

    public int openChildCount() {
        return parent < 0 ? 0 : childCounts[parent];
    }

    /** Sub-items of the open item: an outer arc centered on it, but kept on screen */
    public float[] childPos(int i) {
        float step = (BUBBLE + 8) / SUB_RING;
        float span = step * Math.max(openChildCount() - 1, 0);
        float start = Math.max(-MAX_ANGLE, Math.min(angle(parent) - span / 2, MAX_ANGLE - span));
        return at(start + i * step, SUB_RING);
    }

    private static float distance(float[] p, float x, float y) {
        return (float) Math.hypot(x - p[0], y - p[1]);
    }

    private int itemNear(float x, float y, float best) {
        int found = -1;
        for (int i = 0; i < childCounts.length; i++) {
            float d = distance(itemPos(i), x, y);
            if (d < best) {
                best = d;
                found = i;
            }
        }
        return found;
    }

    /** @return true if the highlight changed */
    public boolean track(float x, float y) {
        int newChild = -1;
        float best = 30;
        for (int i = 0; i < openChildCount(); i++) {
            float d = distance(childPos(i), x, y);
            if (d < best) {
                best = d;
                newChild = i;
            }
        }
        int newParent = newChild < 0 ? itemNear(x, y, 34) : -1;
        // While a sub-menu is open, the finger may brush a neighbour on its way to it:
        // only switch if it lands squarely on that other bubble
        if (newParent >= 0 && newParent != parent && openChildCount() > 0) {
            newParent = itemNear(x, y, 22);
        }
        boolean newOnParent = newParent >= 0;
        if (!newOnParent) {
            newParent = (newChild >= 0 || openChildCount() > 0) ? parent : -1;
        }
        if (newParent == parent && newChild == child && newOnParent == onParent) {
            return false;
        }
        parent = newParent;
        child = newChild;
        onParent = newOnParent;
        return true;
    }

    /** What releasing now selects: {item, -1} for a leaf, {item, sub-item}, or null */
    public int[] picked() {
        if (child >= 0) {
            return new int[] {parent, child};
        }
        if (onParent && parent >= 0 && childCounts[parent] == 0) {
            return new int[] {parent, -1};
        }
        return null;
    }
}
