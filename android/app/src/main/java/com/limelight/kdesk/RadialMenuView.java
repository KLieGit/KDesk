package com.limelight.kdesk;

import android.annotation.SuppressLint;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.drawable.Drawable;
import android.view.HapticFeedbackConstants;
import android.view.View;

/** Draws the red bubbles of the radial menu; the owner feeds it the finger position. */
@SuppressLint("ViewConstructor")
public class RadialMenuView extends View {
    private static final int RED = 0xFFF04545;

    /** A bubble: an icon (or a short label), a title, then an action or sub-items */
    public static class Item {
        final int icon;
        final String label;
        final String title;
        final Runnable action;
        final Item[] children;

        private Item(int icon, String label, String title, Runnable action, Item[] children) {
            this.icon = icon;
            this.label = label;
            this.title = title;
            this.action = action;
            this.children = children;
        }

        public static Item action(int icon, String title, Runnable action) {
            return new Item(icon, null, title, action, new Item[0]);
        }

        public static Item number(String label, String title, Runnable action) {
            return new Item(0, label, title, action, new Item[0]);
        }

        public static Item menu(int icon, String title, Item... children) {
            return new Item(icon, null, title, null, children);
        }
    }

    private final Item[] items;
    private final RadialModel model;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final float dp;

    public RadialMenuView(Context context, Item[] items) {
        super(context);
        this.items = items;
        this.dp = context.getResources().getDisplayMetrics().density;
        int[] counts = new int[items.length];
        for (int i = 0; i < items.length; i++) {
            counts[i] = items[i].children.length;
        }
        model = new RadialModel(counts);
    }

    /** @param y finger height in pixels, in a parent of the given size */
    public void showAt(float y, int width, int height, boolean leftSide) {
        model.showAt(y / dp, width / dp, height / dp, leftSide);
        invalidate();
    }

    public void track(float x, float y) {
        if (model.track(x / dp, y / dp)) {
            performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
            invalidate();
        }
    }

    /** @return the action under the finger, or null */
    public Runnable picked() {
        int[] p = model.picked();
        if (p == null) {
            return null;
        }
        return p[1] < 0 ? items[p[0]].action : items[p[0]].children[p[1]].action;
    }

    @Override
    protected void onDraw(Canvas canvas) {
        canvas.drawColor(0x59000000);
        for (int i = 0; i < items.length; i++) {
            bubble(canvas, items[i], model.itemPos(i), i == model.parent);
        }
        for (int i = 0; i < model.openChildCount(); i++) {
            bubble(canvas, items[model.parent].children[i], model.childPos(i), i == model.child);
        }

        if (model.parent >= 0) {
            Item item = model.child >= 0 ? items[model.parent].children[model.child] : items[model.parent];
            paint.setTextSize(16 * dp);
            paint.setTextAlign(Paint.Align.CENTER);
            float half = paint.measureText(item.title) / 2 + 12 * dp;
            float middle = getWidth() / 2f;
            paint.setColor(RED);
            canvas.drawRoundRect(middle - half, 12 * dp, middle + half, 44 * dp, 10 * dp, 10 * dp, paint);
            paint.setColor(0xFFFFFFFF);
            canvas.drawText(item.title, middle, 33.5f * dp, paint);
        }
    }

    private void bubble(Canvas canvas, Item item, float[] pos, boolean selected) {
        float x = pos[0] * dp, y = pos[1] * dp;
        float scale = selected ? 1.3f : 1f;
        float radius = RadialModel.BUBBLE / 2 * dp * scale;
        if (selected) {
            paint.setColor(0xFFFFFFFF);
            canvas.drawCircle(x, y, radius, paint);
            radius -= 3 * dp;
        }
        paint.setColor(RED);
        canvas.drawCircle(x, y, radius, paint);

        if (item.icon != 0) {
            Drawable icon = getContext().getDrawable(item.icon);
            int half = (int) (11 * dp * scale);
            icon.setBounds((int) x - half, (int) y - half, (int) x + half, (int) y + half);
            icon.draw(canvas);
        } else {
            paint.setColor(0xFFFFFFFF);
            paint.setTextSize(20 * dp * scale);
            paint.setTextAlign(Paint.Align.CENTER);
            paint.setFakeBoldText(true);
            canvas.drawText(item.label, x, y + 7 * dp * scale, paint);
            paint.setFakeBoldText(false);
        }
    }
}
