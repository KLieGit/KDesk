package com.limelight.ui;

import android.database.DataSetObserver;
import android.view.View;
import android.view.ViewGroup;
import android.widget.AbsListView;
import android.widget.BaseAdapter;
import android.widget.GridView;

/** Console-like home: keeps a GridView on a single row (its parent scrolls sideways). */
public final class OneRow {
    private OneRow() {}

    // ponytail: every card is laid out at once (no recycling); fine for dozens of apps, not thousands
    public static void apply(AbsListView list, final BaseAdapter adapter) {
        final GridView grid = (GridView) list;
        final DataSetObserver observer = new DataSetObserver() {
            @Override
            public void onChanged() {
                float density = grid.getResources().getDisplayMetrics().density;
                int column = grid.getLayoutParams().width;
                if (grid.getTag() == null) {
                    grid.setTag(column); // the XML width is one column
                }
                column = (Integer) grid.getTag();
                int padding = grid.getPaddingLeft() + grid.getPaddingRight();
                int spacing = (int) (16 * density + 0.5f);
                int count = Math.max(1, adapter.getCount());
                grid.setNumColumns(count);
                ViewGroup.LayoutParams params = grid.getLayoutParams();
                params.width = count * column + (count - 1) * spacing + padding;
                grid.setLayoutParams(params);
            }
        };
        adapter.registerDataSetObserver(observer);
        grid.addOnAttachStateChangeListener(new View.OnAttachStateChangeListener() {
            @Override
            public void onViewAttachedToWindow(View v) {}

            @Override
            public void onViewDetachedFromWindow(View v) {
                adapter.unregisterDataSetObserver(observer);
                v.removeOnAttachStateChangeListener(this);
            }
        });
        observer.onChanged();
    }
}
