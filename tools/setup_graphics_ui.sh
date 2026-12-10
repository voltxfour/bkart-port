#!/data/data/com.termux/files/usr/bin/bash
set -e

SEARCH_ROOTS=("$HOME/ps2" "$HOME")
MAIN_JAVA=""
JNI_C=""

for root in "${SEARCH_ROOTS[@]}"; do
  [ -d "$root" ] || continue
  if [ -z "$MAIN_JAVA" ]; then
    MAIN_JAVA=$(find "$root" -maxdepth 6 -name "MainActivity.java" 2>/dev/null | head -n 1)
  fi
  if [ -z "$JNI_C" ]; then
    JNI_C=$(find "$root" -maxdepth 6 -name "jni_bridge.c" 2>/dev/null | head -n 1)
  fi
done

echo "MainActivity.java : ${MAIN_JAVA:-TIDAK DITEMUKAN}"
echo "jni_bridge.c    : ${JNI_C:-TIDAK DITEMUKAN}"

if [ -z "$MAIN_JAVA" ] || [ -z "$JNI_C" ]; then
  echo "Cek struktur folder proyek terlebih dahulu:"
  find "$HOME/ps2" -maxdepth 5 2>/dev/null | head -n 60
  exit 1
fi

JAVA_PKG_DIR=$(dirname "$MAIN_JAVA")
GFX_JAVA="$JAVA_PKG_DIR/GraphicsSettings.java"

cat << 'JAVA_EOF' > "$GFX_JAVA"
package com.ps2port.app;

import android.app.Dialog;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.ViewGroup;
import android.view.Window;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

public class GraphicsSettings {
    private static final String PREFS_NAME = "bkart_graphics_prefs";

    public static final int[] RENDER_SCALE_PCT = {25, 50, 75, 100};
    public static final String[] ASPECT_MODES = {"FULL SCREEN", "ASLI 4:3", "16:9"};
    public static final int[] FPS_CAPS = {30, 60};
    public static final String[] ANISO_MODES = {"MATI", "2X", "4X"};
    public static final String[] SCREEN_FILTERS = {"MATI", "SCANLINE", "HALUS"};

    public int renderScaleIdx = 1;
    public int aspectIdx = 0;
    public boolean ultrawide = false;

    public boolean vsync = true;
    public int fpsCapIdx = 0;
    public boolean frameSkip = true;
    public boolean showFps = true;

    public int anisoIdx = 0;
    public boolean antiAliasing = false;
    public boolean bloom = false;
    public boolean fog = true;
    public int filterIdx = 0;

    public static GraphicsSettings load(Context ctx) {
        SharedPreferences sp = ctx.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        GraphicsSettings s = new GraphicsSettings();
        s.renderScaleIdx = clamp(sp.getInt("renderScaleIdx", 1), 0, RENDER_SCALE_PCT.length - 1);
        s.aspectIdx = clamp(sp.getInt("aspectIdx", 0), 0, ASPECT_MODES.length - 1);
        s.ultrawide = sp.getBoolean("ultrawide", false);

        s.vsync = sp.getBoolean("vsync", true);
        s.fpsCapIdx = clamp(sp.getInt("fpsCapIdx", 0), 0, FPS_CAPS.length - 1);
        s.frameSkip = sp.getBoolean("frameSkip", true);
        s.showFps = sp.getBoolean("showFps", true);

        s.anisoIdx = clamp(sp.getInt("anisoIdx", 0), 0, ANISO_MODES.length - 1);
        s.antiAliasing = sp.getBoolean("antiAliasing", false);
        s.bloom = sp.getBoolean("bloom", false);
        s.fog = sp.getBoolean("fog", true);
        s.filterIdx = clamp(sp.getInt("filterIdx", 0), 0, SCREEN_FILTERS.length - 1);
        return s;
    }

    public void save(Context ctx) {
        SharedPreferences.Editor ed = ctx.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE).edit();
        ed.putInt("renderScaleIdx", renderScaleIdx);
        ed.putInt("aspectIdx", aspectIdx);
        ed.putBoolean("ultrawide", ultrawide);

        ed.putBoolean("vsync", vsync);
        ed.putInt("fpsCapIdx", fpsCapIdx);
        ed.putBoolean("frameSkip", frameSkip);
        ed.putBoolean("showFps", showFps);

        ed.putInt("anisoIdx", anisoIdx);
        ed.putBoolean("antiAliasing", antiAliasing);
        ed.putBoolean("bloom", bloom);
        ed.putBoolean("fog", fog);
        ed.putInt("filterIdx", filterIdx);
        ed.apply();
    }

    public int getRenderScalePercent() {
        return RENDER_SCALE_PCT[clamp(renderScaleIdx, 0, RENDER_SCALE_PCT.length - 1)];
    }

    public int[] computeRenderResolution(int surfaceW, int surfaceH) {
        int safeW = Math.max(320, surfaceW);
        int safeH = Math.max(240, surfaceH);
        int w = safeW;
        int h = safeH;

        String mode = ASPECT_MODES[clamp(aspectIdx, 0, ASPECT_MODES.length - 1)];
        if ("ASLI 4:3".equals(mode)) {
            int targetW = (int) (safeH * (4.0f / 3.0f));
            if (targetW <= safeW) w = targetW;
            else h = (int) (safeW * (3.0f / 4.0f));
        } else if ("16:9".equals(mode)) {
            int targetW = (int) (safeH * (16.0f / 9.0f));
            if (targetW <= safeW) w = targetW;
            else h = (int) (safeW * (9.0f / 16.0f));
        }

        float scale = getRenderScalePercent() / 100.0f;
        int rw = Math.max(320, Math.round(w * scale));
        int rh = Math.max(240, Math.round(h * scale));
        return new int[]{rw, rh};
    }

    public String formatRenderResolutionLabel(Context ctx) {
        DisplayMetrics dm = ctx.getResources().getDisplayMetrics();
        int[] res = computeRenderResolution(dm.widthPixels, dm.heightPixels);
        return getRenderScalePercent() + "% (" + res[0] + "x" + res[1] + ")";
    }

    public int getFpsCap() {
        return FPS_CAPS[clamp(fpsCapIdx, 0, FPS_CAPS.length - 1)];
    }

    private static int clamp(int v, int min, int max) {
        return Math.max(min, Math.min(max, v));
    }

    public interface OnChangedListener {
        void onSettingsChanged(GraphicsSettings updated);
    }

    public static Dialog createDialog(Context ctx, OnChangedListener listener) {
        final GraphicsSettings state = load(ctx);
        DisplayMetrics dm = ctx.getResources().getDisplayMetrics();
        int dialogW = (int) (dm.widthPixels * 0.92f);
        int dialogH = (int) (dm.heightPixels * 0.86f);
        int pad = Math.max(8, (int) (dm.density * 10));
        int rowH = Math.max(34, Math.min(48, dialogH / 11));

        final Dialog dialog = new Dialog(ctx, android.R.style.Theme_Translucent_NoTitleBar_Fullscreen);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);

        LinearLayout outer = new LinearLayout(ctx);
        outer.setOrientation(LinearLayout.VERTICAL);
        outer.setPadding(pad, pad, pad, pad);
        outer.setLayoutParams(new ViewGroup.LayoutParams(dialogW, dialogH));

        GradientDrawable panelBg = new GradientDrawable();
        panelBg.setColor(Color.parseColor("#0A1329"));
        panelBg.setCornerRadius(dm.density * 14f);
        panelBg.setStroke((int) (dm.density * 2.5f), Color.parseColor("#F57C00"));
        outer.setBackground(panelBg);

        LinearLayout topBar = new LinearLayout(ctx);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        topBar.setGravity(Gravity.CENTER_VERTICAL);

        TextView title = new TextView(ctx);
        title.setText("PENGATURAN");
        title.setTextColor(Color.parseColor("#FFB300"));
        title.setTextSize(17f);
        title.setTypeface(title.getTypeface(), Typeface.BOLD);
        topBar.addView(title, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Button closeBtn = new Button(ctx);
        closeBtn.setText("X");
        closeBtn.setTextColor(Color.WHITE);
        int closeSz = Math.max(32, (int) (dm.density * 32));
        GradientDrawable closeBg = new GradientDrawable();
        closeBg.setColor(Color.parseColor("#162952"));
        closeBg.setCornerRadius(closeSz / 2f);
        closeBg.setStroke((int) (dm.density * 1.5f), Color.parseColor("#4FC3F7"));
        closeBtn.setBackground(closeBg);
        closeBtn.setPadding(0, 0, 0, 0);
        topBar.addView(closeBtn, new LinearLayout.LayoutParams(closeSz, closeSz));
        outer.addView(topBar);

        String[] tabs = {"UMUM", "GRAPHICS", "KONTROL", "TENTANG"};
        LinearLayout tabRow = new LinearLayout(ctx);
        tabRow.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams tabRowLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tabRowLp.topMargin = pad / 2;
        tabRowLp.bottomMargin = pad / 2;
        outer.addView(tabRow, tabRowLp);

        final LinearLayout contentArea = new LinearLayout(ctx);
        contentArea.setOrientation(LinearLayout.VERTICAL);
        outer.addView(contentArea, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        final Button[] tabButtons = new Button[tabs.length];
        for (int i = 0; i < tabs.length; i++) {
            final int tabIdx = i;
            Button tb = new Button(ctx);
            tb.setText(tabs[i]);
            tb.setTextSize(11f);
            tb.setTypeface(tb.getTypeface(), Typeface.BOLD);
            LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(0, rowH, 1f);
            if (i > 0) tlp.leftMargin = pad / 2;
            tb.setOnClickListener(v -> {
                for (int k = 0; k < tabButtons.length; k++) {
                    GradientDrawable d = new GradientDrawable();
                    d.setCornerRadius(dm.density * 8f);
                    if (k == tabIdx) {
                        d.setColor(Color.parseColor("#E65100"));
                        d.setStroke((int) (dm.density * 1.5f), Color.parseColor("#FFCC80"));
                        tabButtons[k].setTextColor(Color.WHITE);
                    } else {
                        d.setColor(Color.parseColor("#0F2044"));
                        d.setStroke((int) (dm.density * 1.5f), Color.parseColor("#2E5A9E"));
                        tabButtons[k].setTextColor(Color.parseColor("#CFD8DC"));
                    }
                    tabButtons[k].setBackground(d);
                }
                renderTab(ctx, contentArea, state, tabIdx, rowH, pad, dm, listener);
            });
            tabButtons[i] = tb;
            tabRow.addView(tb, tlp);
        }

        closeBtn.setOnClickListener(v -> {
            state.save(ctx);
            if (listener != null) listener.onSettingsChanged(state);
            dialog.dismiss();
        });

        tabButtons[1].performClick();
        dialog.setContentView(outer);
        return dialog;
    }

    private static void renderTab(
            Context ctx,
            LinearLayout host,
            GraphicsSettings state,
            int tabIdx,
            int rowH,
            int pad,
            DisplayMetrics dm,
            OnChangedListener listener
    ) {
        host.removeAllViews();
        if (tabIdx != 1) {
            TextView info = new TextView(ctx);
            info.setTextColor(Color.parseColor("#E0E0E0"));
            info.setTextSize(13f);
            info.setPadding(pad, pad, pad, pad);
            if (tabIdx == 0) {
                info.setText("Profil Target: RAM 3 GB, 64-bit (arm64-v8a), Mali G85.\nAset .DIG dibaca bertahap agar memori tetap aman.");
            } else if (tabIdx == 2) {
                info.setText("Kontrol sentuh & padp aktif.\nSesuaikan resolusi dan batas FPS di tab GRAPHICS.");
            } else {
                info.setText("Bomberman Kart (SLES_513.02) — Native Port.\nFokus stabilitas frame dan efisiensi memori.");
            }
            host.addView(info);
            return;
        }

        ScrollView sv = new ScrollView(ctx);
        LinearLayout grid = new LinearLayout(ctx);
        grid.setOrientation(LinearLayout.VERTICAL);
        sv.addView(grid);
        host.addView(sv);

        LinearLayout twoCol = new LinearLayout(ctx);
        twoCol.setOrientation(LinearLayout.HORIZONTAL);
        grid.addView(twoCol);

        LinearLayout leftCol = new LinearLayout(ctx);
        leftCol.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams leftLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.15f);
        leftLp.rightMargin = pad / 2;
        twoCol.addView(leftCol, leftLp);

        LinearLayout rightCol = new LinearLayout(ctx);
        rightCol.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams rightLp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 0.95f);
        rightLp.leftMargin = pad / 2;
        twoCol.addView(rightCol, rightLp);

        addSectionHeader(ctx, leftCol, "TAMPILAN", dm);
        final TextView[] resValRef = new TextView[1];
        resValRef[0] = addSelectorRow(ctx, leftCol, "RESOLUSI RENDER", state.formatRenderResolutionLabel(ctx), rowH, pad, dm,
                () -> {
                    state.renderScaleIdx = (state.renderScaleIdx + RENDER_SCALE_PCT.length - 1) % RENDER_SCALE_PCT.length;
                    resValRef[0].setText(state.formatRenderResolutionLabel(ctx));
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.renderScaleIdx = (state.renderScaleIdx + 1) % RENDER_SCALE_PCT.length;
                    resValRef[0].setText(state.formatRenderResolutionLabel(ctx));
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] aspectValRef = new TextView[1];
        aspectValRef[0] = addSelectorRow(ctx, leftCol, "RASIO LAYAR", ASPECT_MODES[state.aspectIdx], rowH, pad, dm,
                () -> {
                    state.aspectIdx = (state.aspectIdx + ASPECT_MODES.length - 1) % ASPECT_MODES.length;
                    aspectValRef[0].setText(ASPECT_MODES[state.aspectIdx]);
                    resValRef[0].setText(state.formatRenderResolutionLabel(ctx));
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.aspectIdx = (state.aspectIdx + 1) % ASPECT_MODES.length;
                    aspectValRef[0].setText(ASPECT_MODES[state.aspectIdx]);
                    resValRef[0].setText(state.formatRenderResolutionLabel(ctx));
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] ultraValRef = new TextView[1];
        ultraValRef[0] = addSelectorRow(ctx, leftCol, "ULTRAWIDE", state.ultrawide ? "AKTIF" : "MATI", rowH, pad, dm,
                () -> {
                    state.ultrawide = !state.ultrawide;
                    ultraValRef[0].setText(state.ultrawide ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.ultrawide = !state.ultrawide;
                    ultraValRef[0].setText(state.ultrawide ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        addSectionHeader(ctx, leftCol, "PERFORMA", dm);
        final TextView[] vsyncValRef = new TextView[1];
        vsyncValRef[0] = addSelectorRow(ctx, leftCol, "SINKRONISASI VERTIKAL", state.vsync ? "AKTIF" : "MATI", rowH, pad, dm,
                () -> {
                    state.vsync = !state.vsync;
                    vsyncValRef[0].setText(state.vsync ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.vsync = !state.vsync;
                    vsyncValRef[0].setText(state.vsync ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] fpsCapValRef = new TextView[1];
        fpsCapValRef[0] = addSelectorRow(ctx, leftCol, "FRAME RATE MAKS.", state.getFpsCap() + " FPS", rowH, pad, dm,
                () -> {
                    state.fpsCapIdx = (state.fpsCapIdx + FPS_CAPS.length - 1) % FPS_CAPS.length;
                    fpsCapValRef[0].setText(state.getFpsCap() + " FPS");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.fpsCapIdx = (state.fpsCapIdx + 1) % FPS_CAPS.length;
                    fpsCapValRef[0].setText(state.getFpsCap() + " FPS");
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] skipValRef = new TextView[1];
        skipValRef[0] = addSelectorRow(ctx, leftCol, "LEWATI FRAME", state.frameSkip ? "AKTIF" : "MATI", rowH, pad, dm,
                () -> {
                    state.frameSkip = !state.frameSkip;
                    skipValRef[0].setText(state.frameSkip ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.frameSkip = !state.frameSkip;
                    skipValRef[0].setText(state.frameSkip ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] showFpsValRef = new TextView[1];
        showFpsValRef[0] = addSelectorRow(ctx, leftCol, "PENGHITUNG FPS", state.showFps ? "AKTIF" : "MATI", rowH, pad, dm,
                () -> {
                    state.showFps = !state.showFps;
                    showFpsValRef[0].setText(state.showFps ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.showFps = !state.showFps;
                    showFpsValRef[0].setText(state.showFps ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        addSectionHeader(ctx, rightCol, "KUALITAS", dm);
        final TextView[] anisoValRef = new TextView[1];
        anisoValRef[0] = addSelectorRow(ctx, rightCol, "FILTER ANISOTROPIK", ANISO_MODES[state.anisoIdx], rowH, pad, dm,
                () -> {
                    state.anisoIdx = (state.anisoIdx + ANISO_MODES.length - 1) % ANISO_MODES.length;
                    anisoValRef[0].setText(ANISO_MODES[state.anisoIdx]);
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.anisoIdx = (state.anisoIdx + 1) % ANISO_MODES.length;
                    anisoValRef[0].setText(ANISO_MODES[state.anisoIdx]);
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] aaValRef = new TextView[1];
        aaValRef[0] = addSelectorRow(ctx, rightCol, "ANTI-ALIASING", state.antiAliasing ? "AKTIF" : "MATI", rowH, pad, dm,
                () -> {
                    state.antiAliasing = !state.antiAliasing;
                    aaValRef[0].setText(state.antiAliasing ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.antiAliasing = !state.antiAliasing;
                    aaValRef[0].setText(state.antiAliasing ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] bloomValRef = new TextView[1];
        bloomValRef[0] = addSelectorRow(ctx, rightCol, "BLOOM", state.bloom ? "AKTIF" : "MATI", rowH, pad, dm,
                () -> {
                    state.bloom = !state.bloom;
                    bloomValRef[0].setText(state.bloom ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.bloom = !state.bloom;
                    bloomValRef[0].setText(state.bloom ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] fogValRef = new TextView[1];
        fogValRef[0] = addSelectorRow(ctx, rightCol, "KABUT", state.fog ? "AKTIF" : "MATI", rowH, pad, dm,
                () -> {
                    state.fog = !state.fog;
                    fogValRef[0].setText(state.fog ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.fog = !state.fog;
                    fogValRef[0].setText(state.fog ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] filterValRef = new TextView[1];
        filterValRef[0] = addSelectorRow(ctx, rightCol, "FILTER LAYAR", SCREEN_FILTERS[state.filterIdx], rowH, pad, dm,
                () -> {
                    state.filterIdx = (state.filterIdx + SCREEN_FILTERS.length - 1) % SCREEN_FILTERS.length;
                    filterValRef[0].setText(SCREEN_FILTERS[state.filterIdx]);
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.filterIdx = (state.filterIdx + 1) % SCREEN_FILTERS.length;
                    filterValRef[0].setText(SCREEN_FILTERS[state.filterIdx]);
                    applyAndNotify(ctx, state, listener);
                });
    }

    private static void applyAndNotify(Context ctx, GraphicsSettings state, OnChangedListener listener) {
        state.save(ctx);
        if (listener != null) listener.onSettingsChanged(state);
    }

    private static void addSectionHeader(Context ctx, LinearLayout parent, String label, DisplayMetrics dm) {
        TextView tv = new TextView(ctx);
        tv.setText(label);
        tv.setTextColor(Color.parseColor("#FFB300"));
        tv.setTextSize(11f);
        tv.setTypeface(tv.getTypeface(), Typeface.BOLD);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = (int) (dm.density * 6);
        lp.bottomMargin = (int) (dm.density * 3);
        parent.addView(tv, lp);
    }

    private static TextView addSelectorRow(
            Context ctx,
            LinearLayout parent,
            String title,
            String initialValue,
            int rowH,
            int pad,
            DisplayMetrics dm,
            Runnable onPrev,
            Runnable onNext
    ) {
        LinearLayout box = new LinearLayout(ctx);
        box.setOrientation(LinearLayout.HORIZONTAL);
        box.setGravity(Gravity.CENTER_VERTICAL);
        box.setPadding(pad / 2, 2, pad / 2, 2);

        GradientDrawable boxBg = new GradientDrawable();
        boxBg.setColor(Color.parseColor("#0B1936"));
        boxBg.setCornerRadius(dm.density * 6f);
        boxBg.setStroke((int) (dm.density * 1.2f), Color.parseColor("#2A5298"));
        box.setBackground(boxBg);

        LinearLayout.LayoutParams boxLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, rowH);
        boxLp.bottomMargin = (int) (dm.density * 4);
        parent.addView(box, boxLp);

        TextView lbl = new TextView(ctx);
        lbl.setText(title);
        lbl.setTextColor(Color.WHITE);
        lbl.setTextSize(10.5f);
        lbl.setSingleLine(true);
        box.addView(lbl, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.0f));

        int arrowW = Math.max(26, (int) (dm.density * 26));
        Button prevBtn = makeArrowButton(ctx, "◀", dm);
        prevBtn.setOnClickListener(v -> onPrev.run());
        box.addView(prevBtn, new LinearLayout.LayoutParams(arrowW, rowH - 8));

        TextView valTv = new TextView(ctx);
        valTv.setText(initialValue);
        valTv.setTextColor(Color.WHITE);
        valTv.setTextSize(10.5f);
        valTv.setTypeface(valTv.getTypeface(), Typeface.BOLD);
        valTv.setGravity(Gravity.CENTER);
        valTv.setSingleLine(true);
        LinearLayout.LayoutParams valLp = new LinearLayout.LayoutParams(0, rowH - 8, 1.05f);
        valLp.leftMargin = 3;
        valLp.rightMargin = 3;
        GradientDrawable valBg = new GradientDrawable();
        valBg.setColor(Color.parseColor("#132956"));
        valBg.setCornerRadius(dm.density * 4f);
        valTv.setBackground(valBg);
        box.addView(valTv, valLp);

        Button nextBtn = makeArrowButton(ctx, "▶", dm);
        nextBtn.setOnClickListener(v -> onNext.run());
        box.addView(nextBtn, new LinearLayout.LayoutParams(arrowW, rowH - 8));

        return valTv;
    }

    private static Button makeArrowButton(Context ctx, String symbol, DisplayMetrics dm) {
        Button b = new Button(ctx);
        b.setText(symbol);
        b.setTextColor(Color.WHITE);
        b.setTextSize(10f);
        b.setPadding(0, 0, 0, 0);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.parseColor("#081226"));
        bg.setCornerRadius(dm.density * 4f);
        bg.setStroke((int) (dm.density * 1f), Color.parseColor("#3B6EC4"));
        b.setBackground(bg);
        return b;
    }
}
JAVA_EOF

if ! grep -q "nativeApplyGraphicsSettings" "$JNI_C"; then
  cat << 'C_EOF' >> "$JNI_C"

#include <jni.h>

typedef struct {
    int render_w;
    int render_h;
    int ultrawide;
    int vsync;
    int fps_cap;
    int frame_skip;
    int show_fps;
    int aniso_mode;
    int anti_aliasing;
    int bloom;
    int fog;
    int screen_filter;
} BkartGraphicsConfig;

static BkartGraphicsConfig g_bkart_gfx = {
    .render_w = 640,
    .render_h = 280,
    .ultrawide = 0,
    .vsync = 1,
    .fps_cap = 30,
    .frame_skip = 1,
    .show_fps = 1,
    .aniso_mode = 0,
    .anti_aliasing = 0,
    .bloom = 0,
    .fog = 1,
    .screen_filter = 0
};

JNIEXPORT void JNICALL
Java_com_ps2port_app_MainActivity_nativeApplyGraphicsSettings(
        JNIEnv* env, jobject thiz,
        jint render_w, jint render_h, jint ultrawide,
        jint vsync, jint fps_cap, jint frame_skip, jint show_fps,
        jint aniso_mode, jint anti_aliasing, jint bloom, jint fog, jint screen_filter) {
    (void)env;
    (void)thiz;
    g_bkart_gfx.render_w = render_w > 0 ? render_w : 640;
    g_bkart_gfx.render_h = render_h > 0 ? render_h : 280;
    g_bkart_gfx.ultrawide = ultrawide;
    g_bkart_gfx.vsync = vsync;
    g_bkart_gfx.fps_cap = fps_cap > 0 ? fps_cap : 30;
    g_bkart_gfx.frame_skip = frame_skip;
    g_bkart_gfx.show_fps = show_fps;
    g_bkart_gfx.aniso_mode = aniso_mode;
    g_bkart_gfx.anti_aliasing = anti_aliasing;
    g_bkart_gfx.bloom = bloom;
    g_bkart_gfx.fog = fog;
    g_bkart_gfx.screen_filter = screen_filter;
}
C_EOF
fi

REPO_DIR=$(git -C "$(dirname "$MAIN_JAVA")" rev-parse --show-toplevel 2>/dev/null || true)
if [ -n "$REPO_DIR" ]; then
  echo "Repo Git: $REPO_DIR"
  git -C "$REPO_DIR" status -s
  echo ""
  echo "Untuk mengirim ke GitHub Actions, jalankan:"
  echo "  git -C \"$REPO_DIR\" add -A && git -C \"$REPO_DIR\" commit -m \"Add adaptive GraphicsSettings UI\" && git -C \"$REPO_DIR\" push"
fi
