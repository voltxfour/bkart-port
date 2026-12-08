package com.ps2port.app;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.graphics.Bitmap;
import android.os.Bundle;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;


public class MainActivity extends Activity {
    private void attachBatch9Controls(final TextView statusView) {
        if (statusView == null || !(statusView.getParent() instanceof LinearLayout)) {
            return;
        }
        LinearLayout parent = (LinearLayout) statusView.getParent();
        if (parent.findViewWithTag("batch9_panel") != null) {
            return;
        }
        LinearLayout panel = new LinearLayout(this);
        panel.setTag("batch9_panel");
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setPadding(0, 16, 0, 0);

        final ImageView preview = new ImageView(this);
        int[] px = renderPreviewArgb();
        if (px != null && px.length == 320 * 240) {
            Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
            bmp.setPixels(px, 0, 320, 0, 0, 320, 240);
            preview.setImageBitmap(bmp);
        }
        panel.addView(preview, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                360
        ));

        Button btnPressX = new Button(this);
        btnPressX.setText("Tekan Tombol X (Pad)");
        btnPressX.setOnClickListener(v -> {
            setPadButtonState(0xBFFF);
            int[] updated = renderPreviewArgb();
            if (updated != null && updated.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            statusView.append("\nBatch9 PAD: X ditekan (0xbfff)");
        });
        panel.addView(btnPressX);

        Button btnRelease = new Button(this);
        btnRelease.setText("Lepas Tombol Pad");
        btnRelease.setOnClickListener(v -> {
            setPadButtonState(0xFFFF);
            int[] updated = renderPreviewArgb();
            if (updated != null && updated.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            statusView.append("\nBatch9 PAD: dilepas (0xffff)");
        });
        panel.addView(btnRelease);
        parent.addView(panel);
    }

    private static final int REQ_PICK_DISC = 1001;

    static {
        System.loadLibrary("ps2_r5900");
    }

    private TextView statusView;
    private TextView discView;

    public native String runNativeSmoke();
    public native String inspectDiscFd(int fd, String displayName);
    public native void setPadButtonState(int buttonsActiveLow);
    public native int[] renderPreviewArgb();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        int pad = (int) (24 * getResources().getDisplayMetrics().density);
        root.setPadding(pad, pad, pad, pad);

        statusView = new TextView(this);
        statusView.setGravity(Gravity.CENTER);
        statusView.setTextSize(14f);
        statusView.setText(runNativeSmoke());

        Button pickBtn = new Button(this);
        pickBtn.setText("Pilih File Game (.BIN / .ISO)");
        pickBtn.setOnClickListener(v -> openDiscPicker());

        discView = new TextView(this);
        discView.setGravity(Gravity.CENTER);
        discView.setTextSize(13f);
        discView.setPadding(0, pad / 2, 0, 0);
        discView.setText("Belum ada file .bin / .iso dipilih");

        root.addView(statusView);
        root.addView(pickBtn);
        root.addView(discView);
        /* batch9 hook */
        setContentView(root);
    }

    private void openDiscPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        startActivityForResult(intent, REQ_PICK_DISC);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQ_PICK_DISC && resultCode == RESULT_OK && data != null && data.getData() != null) {
            Uri uri = data.getData();
            String name = queryDisplayName(uri);
            try (ParcelFileDescriptor pfd = getContentResolver().openFileDescriptor(uri, "r")) {
                if (pfd != null) {
                    discView.setText(inspectDiscFd(pfd.getFd(), name));
                } else {
                    discView.setText("Gagal membuka file descriptor untuk " + name);
                }
            } catch (Exception e) {
                discView.setText("Error: " + e.getMessage());
            }
        }
    }

    private String queryDisplayName(Uri uri) {
        String result = uri.getLastPathSegment();
        try (Cursor cursor = getContentResolver().query(uri, null, null, null, null)) {
            if (cursor != null && cursor.moveToFirst()) {
                int idx = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (idx >= 0) {
                    result = cursor.getString(idx);
                }
            }
        } catch (Exception ignored) {
        }
        return result != null ? result : "disc";
    }
}
