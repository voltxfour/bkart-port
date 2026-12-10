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
import android.util.TypedValue;

public class GraphicsSettings {
    private static final String PREFS_NAME = "bkart_settings_v2";

    public static final String[] LANGUAGES = {"INGGRIS", "INDONESIA"};
    public static final String[] AUDIO_OUTPUTS = {"OTOMATIS", "MONO", "2.0 STEREO", "5.1 SURROUND"};

    public static final int[] RENDER_SCALE_PCT = {
        10, 15, 20, 25, 30, 35, 40, 45, 50, 55,
        60, 65, 70, 75, 80, 85, 90, 95, 100
    };
    public static final String[] ASPECT_MODES = {
        "FULL SCREEN", "1:1", "5:4", "4:3", "3:2", "16:10",
        "16:9", "18:9", "19.5:9", "20:9", "21:9"
    };
    public static final int[] FPS_CAPS = {30, 60};
    public static final String[] FPS_POSITIONS = {
        "ATAS TENGAH", "KIRI ATAS", "KANAN ATAS",
        "KIRI BAWAH", "BAWAH TENGAH", "KANAN BAWAH"
    };
    public static final String[] ANISO_MODES = {"BAWAAN GAME", "2X", "4X", "8X", "16X"};
    public static final String[] SCREEN_FILTERS = {"MATI", "TAJAM", "CERAH", "GARIS CRT", "CRT", "HDR"};

    public static final String[] CONTROL_LAYOUTS = {
        "STANDAR", "BAR ATAS", "RINGKAS", "BAHU RENDAH", "BESAR", "RPG", "MOBA (MINIMAL)"
    };
    public static final String[] DIRECTION_MODES = {"DPAD", "ANALOG"};
    public static final String[] ANALOG_MODES = {"MENGAMBANG", "TETAP"};

    // UMUM
    public int langIdx = 1;           // INDONESIA
    public int audioOutIdx = 0;       // OTOMATIS
    public int menuMusicPct = 50;     // 0..100 (kelipatan 5)

    // GRAPHICS - TAMPILAN
    public int renderScaleIdx = 8;    // 50% (ringan untuk RAM 3GB + Mali G85)
    public int aspectIdx = 0;         // FULL SCREEN
    public boolean ultrawide = false;

    // GRAPHICS - PERFORMA
    public boolean vsync = true;
    public int fpsCapIdx = 0;         // 30 FPS
    public boolean frameSkip = true;
    public boolean showFps = true;
    public int fpsPosIdx = 0;         // ATAS TENGAH
    public boolean showCpu = false;
    public boolean showTemp = false;

    // GRAPHICS - KUALITAS
    public int anisoIdx = 0;          // BAWAAN GAME
    public boolean antiAliasing = false;
    public boolean bloom = false;
    public boolean fog = true;
    public int filterIdx = 0;         // MATI

    // KONTROL
    public int controlLayoutIdx = 6;  // MOBA (MINIMAL)
    public int dirModeIdx = 0;        // DPAD
    public int analogModeIdx = 0;     // MENGAMBANG
    public int controlAlphaPct = 80;  // 10..100 (kelipatan 5)
    public int controlScalePct = 100; // 50..150 (kelipatan 5)

    public static GraphicsSettings load(Context ctx) {
        SharedPreferences sp = ctx.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        GraphicsSettings s = new GraphicsSettings();
        s.langIdx = clamp(sp.getInt("langIdx", 1), 0, LANGUAGES.length - 1);
        s.audioOutIdx = clamp(sp.getInt("audioOutIdx", 0), 0, AUDIO_OUTPUTS.length - 1);
        s.menuMusicPct = clampStep5(sp.getInt("menuMusicPct", 50), 0, 100);

        s.renderScaleIdx = clamp(sp.getInt("renderScaleIdx", 8), 0, RENDER_SCALE_PCT.length - 1);
        s.aspectIdx = clamp(sp.getInt("aspectIdx", 0), 0, ASPECT_MODES.length - 1);
        s.ultrawide = sp.getBoolean("ultrawide", false);

        s.vsync = sp.getBoolean("vsync", true);
        s.fpsCapIdx = clamp(sp.getInt("fpsCapIdx", 0), 0, FPS_CAPS.length - 1);
        s.frameSkip = sp.getBoolean("frameSkip", true);
        s.showFps = sp.getBoolean("showFps", true);
        s.fpsPosIdx = clamp(sp.getInt("fpsPosIdx", 0), 0, FPS_POSITIONS.length - 1);
        s.showCpu = sp.getBoolean("showCpu", false);
        s.showTemp = sp.getBoolean("showTemp", false);

        s.anisoIdx = clamp(sp.getInt("anisoIdx", 0), 0, ANISO_MODES.length - 1);
        s.antiAliasing = sp.getBoolean("antiAliasing", false);
        s.bloom = sp.getBoolean("bloom", false);
        s.fog = sp.getBoolean("fog", true);
        s.filterIdx = clamp(sp.getInt("filterIdx", 0), 0, SCREEN_FILTERS.length - 1);

        s.controlLayoutIdx = clamp(sp.getInt("controlLayoutIdx", 6), 0, CONTROL_LAYOUTS.length - 1);
        s.dirModeIdx = clamp(sp.getInt("dirModeIdx", 0), 0, DIRECTION_MODES.length - 1);
        s.analogModeIdx = clamp(sp.getInt("analogModeIdx", 0), 0, ANALOG_MODES.length - 1);
        s.controlAlphaPct = clampStep5(sp.getInt("controlAlphaPct", 80), 10, 100);
        s.controlScalePct = clampStep5(sp.getInt("controlScalePct", 100), 50, 150);
        return s;
    }

    public void save(Context ctx) {
        SharedPreferences.Editor ed = ctx.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE).edit();
        ed.putInt("langIdx", langIdx);
        ed.putInt("audioOutIdx", audioOutIdx);
        ed.putInt("menuMusicPct", menuMusicPct);

        ed.putInt("renderScaleIdx", renderScaleIdx);
        ed.putInt("aspectIdx", aspectIdx);
        ed.putBoolean("ultrawide", ultrawide);

        ed.putBoolean("vsync", vsync);
        ed.putInt("fpsCapIdx", fpsCapIdx);
        ed.putBoolean("frameSkip", frameSkip);
        ed.putBoolean("showFps", showFps);
        ed.putInt("fpsPosIdx", fpsPosIdx);
        ed.putBoolean("showCpu", showCpu);
        ed.putBoolean("showTemp", showTemp);

        ed.putInt("anisoIdx", anisoIdx);
        ed.putBoolean("antiAliasing", antiAliasing);
        ed.putBoolean("bloom", bloom);
        ed.putBoolean("fog", fog);
        ed.putInt("filterIdx", filterIdx);

        ed.putInt("controlLayoutIdx", controlLayoutIdx);
        ed.putInt("dirModeIdx", dirModeIdx);
        ed.putInt("analogModeIdx", analogModeIdx);
        ed.putInt("controlAlphaPct", controlAlphaPct);
        ed.putInt("controlScalePct", controlScalePct);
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
        Float ratio = parseAspectRatio(mode);
        if (ratio != null && ratio > 0f) {
            int targetW = Math.round(safeH * ratio);
            if (targetW <= safeW) {
                w = targetW;
            } else {
                h = Math.round(safeW / ratio);
            }
        }

        float scale = getRenderScalePercent() / 100.0f;
        int rw = Math.max(160, Math.round(w * scale));
        int rh = Math.max(120, Math.round(h * scale));
        return new int[]{rw, rh};
    }

    private static Float parseAspectRatio(String mode) {
        switch (mode) {
            case "1:1": return 1.0f;
            case "5:4": return 5.0f / 4.0f;
            case "4:3": return 4.0f / 3.0f;
            case "3:2": return 3.0f / 2.0f;
            case "16:10": return 16.0f / 10.0f;
            case "16:9": return 16.0f / 9.0f;
            case "18:9": return 18.0f / 9.0f;
            case "19.5:9": return 19.5f / 9.0f;
            case "20:9": return 20.0f / 9.0f;
            case "21:9": return 21.0f / 9.0f;
            default: return null;
        }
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

    private static int clampStep5(int v, int min, int max) {
        int snapped = Math.round(v / 5.0f) * 5;
        return clamp(snapped, min, max);
    }

    public interface OnChangedListener {
        void onSettingsChanged(GraphicsSettings updated);
        void onOpenControlEditor(GraphicsSettings current);
    }

    public static Dialog createDialog(Context ctx, OnChangedListener listener) {
        final GraphicsSettings state = load(ctx);
        DisplayMetrics dm = ctx.getResources().getDisplayMetrics();
        int screenW = dm.widthPixels;
        int screenH = dm.heightPixels;
        int dialogW = Math.round(screenW * 0.94f);
        int dialogH = Math.round(screenH * 0.88f);
        int pad = Math.max(6, Math.round(Math.min(screenW, screenH) * 0.014f));
        int rowH = Math.max(30, Math.min(46, dialogH / 10));
        float spScale = Math.max(0.82f, Math.min(1.15f, screenH / 720f));

        final Dialog dialog = new Dialog(ctx, android.R.style.Theme_Translucent_NoTitleBar_Fullscreen);
        dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);

        LinearLayout outer = new LinearLayout(ctx);
        outer.setOrientation(LinearLayout.VERTICAL);
        outer.setPadding(pad, pad, pad, pad);
        outer.setLayoutParams(new ViewGroup.LayoutParams(dialogW, dialogH));

        GradientDrawable panelBg = new GradientDrawable();
        panelBg.setColor(Color.parseColor("#071126"));
        panelBg.setCornerRadius(dm.density * 14f);
        panelBg.setStroke(Math.max(2, Math.round(dm.density * 2.5f)), Color.parseColor("#FF7A00"));
        outer.setBackground(panelBg);

        LinearLayout topBar = new LinearLayout(ctx);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        topBar.setGravity(Gravity.CENTER_VERTICAL);

        TextView title = new TextView(ctx);
        title.setText("PENGATURAN");
        title.setTextColor(Color.parseColor("#FFB300"));
        title.setTextSize(16f * spScale);
        title.setTypeface(title.getTypeface(), Typeface.BOLD);
        topBar.addView(title, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Button closeBtn = new Button(ctx);
        closeBtn.setText("X");
        closeBtn.setTextColor(Color.WHITE);
        closeBtn.setTextSize(12f * spScale);
        int closeSz = Math.max(28, Math.min(40, Math.round(dialogH * 0.085f)));
        GradientDrawable closeBg = new GradientDrawable();
        closeBg.setColor(Color.parseColor("#13264D"));
        closeBg.setCornerRadius(closeSz / 2f);
        closeBg.setStroke(Math.max(1, Math.round(dm.density * 1.5f)), Color.parseColor("#4FC3F7"));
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

        int tabSidePad = Math.max(2, Math.round(dm.density * 3f));
        int tabVertPad = Math.max(2, Math.round(dm.density * 2f));
        int tabGap = Math.max(2, pad / 4);
        final Button[] tabButtons = new Button[tabs.length];
        for (int i = 0; i < tabs.length; i++) {
            final int tabIdx = i;
            Button tb = new Button(ctx);
            tb.setText(tabs[i]);
            tb.setAllCaps(false);
            tb.setMinimumWidth(0);
            tb.setMinWidth(0);
            tb.setPadding(tabSidePad, tabVertPad, tabSidePad, tabVertPad);
            tb.setTextSize(TypedValue.COMPLEX_UNIT_SP, Math.min(10.5f, 9.5f * spScale));
            tb.setMaxLines(1);
            tb.setSingleLine(true);
            tb.setEllipsize(null);
            tb.setGravity(Gravity.CENTER);
            tb.setTypeface(tb.getTypeface(), Typeface.BOLD);
            LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(0, rowH, 1f);
            if (i > 0) tlp.leftMargin = tabGap;
            tb.setOnClickListener(v -> {
                for (int k = 0; k < tabButtons.length; k++) {
                    GradientDrawable d = new GradientDrawable();
                    d.setCornerRadius(dm.density * 8f);
                    if (k == tabIdx) {
                        d.setColor(Color.parseColor("#E65100"));
                        d.setStroke(Math.max(1, Math.round(dm.density * 1.5f)), Color.parseColor("#FFCC80"));
                        tabButtons[k].setTextColor(Color.WHITE);
                    } else {
                        d.setColor(Color.parseColor("#0D1F42"));
                        d.setStroke(Math.max(1, Math.round(dm.density * 1.5f)), Color.parseColor("#2A5298"));
                        tabButtons[k].setTextColor(Color.parseColor("#CFD8DC"));
                    }
                    tabButtons[k].setBackground(d);
                }
                renderTab(dialog, ctx, contentArea, state, tabIdx, rowH, pad, dm, spScale, listener);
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
            Dialog dialog,
            Context ctx,
            LinearLayout host,
            GraphicsSettings state,
            int tabIdx,
            int rowH,
            int pad,
            DisplayMetrics dm,
            float spScale,
            OnChangedListener listener
    ) {
        host.removeAllViews();

        if (tabIdx == 0) {
            ScrollView sv = new ScrollView(ctx);
            LinearLayout col = new LinearLayout(ctx);
            col.setOrientation(LinearLayout.VERTICAL);
            sv.addView(col);
            host.addView(sv);

            addSectionHeader(ctx, col, "PERMAINAN", dm, spScale);
            final TextView[] langRef = new TextView[1];
            langRef[0] = addSelectorRow(ctx, col, "BAHASA", LANGUAGES[state.langIdx], rowH, pad, dm, spScale,
                    () -> {
                        state.langIdx = (state.langIdx + LANGUAGES.length - 1) % LANGUAGES.length;
                        langRef[0].setText(LANGUAGES[state.langIdx]);
                        applyAndNotify(ctx, state, listener);
                    },
                    () -> {
                        state.langIdx = (state.langIdx + 1) % LANGUAGES.length;
                        langRef[0].setText(LANGUAGES[state.langIdx]);
                        applyAndNotify(ctx, state, listener);
                    });

            addSectionHeader(ctx, col, "AUDIO", dm, spScale);
            final TextView[] audRef = new TextView[1];
            audRef[0] = addSelectorRow(ctx, col, "KELUARAN AUDIO", AUDIO_OUTPUTS[state.audioOutIdx], rowH, pad, dm, spScale,
                    () -> {
                        state.audioOutIdx = (state.audioOutIdx + AUDIO_OUTPUTS.length - 1) % AUDIO_OUTPUTS.length;
                        audRef[0].setText(AUDIO_OUTPUTS[state.audioOutIdx]);
                        applyAndNotify(ctx, state, listener);
                    },
                    () -> {
                        state.audioOutIdx = (state.audioOutIdx + 1) % AUDIO_OUTPUTS.length;
                        audRef[0].setText(AUDIO_OUTPUTS[state.audioOutIdx]);
                        applyAndNotify(ctx, state, listener);
                    });

            final TextView[] volRef = new TextView[1];
            volRef[0] = addSelectorRow(ctx, col, "VOLUME MUSIK MENU", state.menuMusicPct + "%", rowH, pad, dm, spScale,
                    () -> {
                        state.menuMusicPct = clampStep5(state.menuMusicPct - 5, 0, 100);
                        volRef[0].setText(state.menuMusicPct + "%");
                        applyAndNotify(ctx, state, listener);
                    },
                    () -> {
                        state.menuMusicPct = clampStep5(state.menuMusicPct + 5, 0, 100);
                        volRef[0].setText(state.menuMusicPct + "%");
                        applyAndNotify(ctx, state, listener);
                    });
            return;
        }

        if (tabIdx == 2) {
            final int[] subTab = {0}; // 0 = SENTUH, 1 = GAMEPAD
            LinearLayout subRow = new LinearLayout(ctx);
            subRow.setOrientation(LinearLayout.HORIZONTAL);
            LinearLayout.LayoutParams subLp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            subLp.bottomMargin = pad / 2;
            host.addView(subRow, subLp);

            final LinearLayout subBody = new LinearLayout(ctx);
            subBody.setOrientation(LinearLayout.VERTICAL);
            host.addView(subBody, new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

            Button btnTouch = new Button(ctx);
            btnTouch.setText("SENTUH");
            btnTouch.setTextSize(10.5f * spScale);
            btnTouch.setTypeface(btnTouch.getTypeface(), Typeface.BOLD);

            Button btnPad = new Button(ctx);
            btnPad.setText("GAMEPAD");
            btnPad.setTextSize(10.5f * spScale);
            btnPad.setTypeface(btnPad.getTypeface(), Typeface.BOLD);

            LinearLayout.LayoutParams tLp = new LinearLayout.LayoutParams(0, rowH, 1f);
            tLp.rightMargin = pad / 4;
            LinearLayout.LayoutParams pLp = new LinearLayout.LayoutParams(0, rowH, 1f);
            pLp.leftMargin = pad / 4;

            Runnable rebuildSub = new Runnable() {
                @Override
                public void run() {
                    GradientDrawable aBg = new GradientDrawable();
                    aBg.setCornerRadius(dm.density * 8f);
                    GradientDrawable bBg = new GradientDrawable();
                    bBg.setCornerRadius(dm.density * 8f);

                    if (subTab[0] == 0) {
                        aBg.setColor(Color.parseColor("#E65100"));
                        aBg.setStroke(Math.max(1, Math.round(dm.density * 1.5f)), Color.parseColor("#FFCC80"));
                        bBg.setColor(Color.parseColor("#0D1F42"));
                        bBg.setStroke(Math.max(1, Math.round(dm.density * 1.5f)), Color.parseColor("#2A5298"));
                    } else {
                        bBg.setColor(Color.parseColor("#E65100"));
                        bBg.setStroke(Math.max(1, Math.round(dm.density * 1.5f)), Color.parseColor("#FFCC80"));
                        aBg.setColor(Color.parseColor("#0D1F42"));
                        aBg.setStroke(Math.max(1, Math.round(dm.density * 1.5f)), Color.parseColor("#2A5298"));
                    }
                    btnTouch.setBackground(aBg);
                    btnPad.setBackground(bBg);

                    subBody.removeAllViews();
                    ScrollView sv = new ScrollView(ctx);
                    LinearLayout col = new LinearLayout(ctx);
                    col.setOrientation(LinearLayout.VERTICAL);
                    sv.addView(col);
                    subBody.addView(sv);

                    if (subTab[0] == 1) {
                        addSectionHeader(ctx, col, "GAMEPAD", dm, spScale);
                        TextView padInfo = new TextView(ctx);
                        padInfo.setTextColor(Color.parseColor("#E0E0E0"));
                        padInfo.setTextSize(12f * spScale);
                        padInfo.setPadding(pad / 2, pad / 2, pad / 2, pad / 2);
                        padInfo.setText("Pemetaan tombol kontrol fisik / padp aktif.\nGunakan tab SENTUH untuk tata letak layar sentuh.");
                        col.addView(padInfo);
                        return;
                    }

                    addSectionHeader(ctx, col, "SENTUH", dm, spScale);
                    final TextView[] layRef = new TextView[1];
                    layRef[0] = addSelectorRow(ctx, col, "TATA LETAK KONTROL", CONTROL_LAYOUTS[state.controlLayoutIdx], rowH, pad, dm, spScale,
                            () -> {
                                state.controlLayoutIdx = (state.controlLayoutIdx + CONTROL_LAYOUTS.length - 1) % CONTROL_LAYOUTS.length;
                                layRef[0].setText(CONTROL_LAYOUTS[state.controlLayoutIdx]);
                                applyAndNotify(ctx, state, listener);
                            },
                            () -> {
                                state.controlLayoutIdx = (state.controlLayoutIdx + 1) % CONTROL_LAYOUTS.length;
                                layRef[0].setText(CONTROL_LAYOUTS[state.controlLayoutIdx]);
                                applyAndNotify(ctx, state, listener);
                            });

                    final TextView[] dirRef = new TextView[1];
                    dirRef[0] = addSelectorRow(ctx, col, "MODE ARAH", DIRECTION_MODES[state.dirModeIdx], rowH, pad, dm, spScale,
                            () -> {
                                state.dirModeIdx = (state.dirModeIdx + DIRECTION_MODES.length - 1) % DIRECTION_MODES.length;
                                dirRef[0].setText(DIRECTION_MODES[state.dirModeIdx]);
                                applyAndNotify(ctx, state, listener);
                            },
                            () -> {
                                state.dirModeIdx = (state.dirModeIdx + 1) % DIRECTION_MODES.length;
                                dirRef[0].setText(DIRECTION_MODES[state.dirModeIdx]);
                                applyAndNotify(ctx, state, listener);
                            });

                    final TextView[] anaRef = new TextView[1];
                    anaRef[0] = addSelectorRow(ctx, col, "MODE ANALOG", ANALOG_MODES[state.analogModeIdx], rowH, pad, dm, spScale,
                            () -> {
                                state.analogModeIdx = (state.analogModeIdx + ANALOG_MODES.length - 1) % ANALOG_MODES.length;
                                anaRef[0].setText(ANALOG_MODES[state.analogModeIdx]);
                                applyAndNotify(ctx, state, listener);
                            },
                            () -> {
                                state.analogModeIdx = (state.analogModeIdx + 1) % ANALOG_MODES.length;
                                anaRef[0].setText(ANALOG_MODES[state.analogModeIdx]);
                                applyAndNotify(ctx, state, listener);
                            });

                    final TextView[] alpRef = new TextView[1];
                    alpRef[0] = addSelectorRow(ctx, col, "TRANSPARANSI KONTROL", state.controlAlphaPct + "%", rowH, pad, dm, spScale,
                            () -> {
                                state.controlAlphaPct = clampStep5(state.controlAlphaPct - 5, 10, 100);
                                alpRef[0].setText(state.controlAlphaPct + "%");
                                applyAndNotify(ctx, state, listener);
                            },
                            () -> {
                                state.controlAlphaPct = clampStep5(state.controlAlphaPct + 5, 10, 100);
                                alpRef[0].setText(state.controlAlphaPct + "%");
                                applyAndNotify(ctx, state, listener);
                            });

                    final TextView[] szRef = new TextView[1];
                    szRef[0] = addSelectorRow(ctx, col, "UKURAN KONTROL", state.controlScalePct + "%", rowH, pad, dm, spScale,
                            () -> {
                                state.controlScalePct = clampStep5(state.controlScalePct - 5, 50, 150);
                                szRef[0].setText(state.controlScalePct + "%");
                                applyAndNotify(ctx, state, listener);
                            },
                            () -> {
                                state.controlScalePct = clampStep5(state.controlScalePct + 5, 50, 150);
                                szRef[0].setText(state.controlScalePct + "%");
                                applyAndNotify(ctx, state, listener);
                            });

                    Button posBtn = new Button(ctx);
                    posBtn.setText("UBAH POSISI KONTROL — BUKA");
                    posBtn.setTextColor(Color.WHITE);
                    posBtn.setTextSize(10.5f * spScale);
                    posBtn.setTypeface(posBtn.getTypeface(), Typeface.BOLD);
                    GradientDrawable pBtnBg = new GradientDrawable();
                    pBtnBg.setColor(Color.parseColor("#132956"));
                    pBtnBg.setCornerRadius(dm.density * 6f);
                    pBtnBg.setStroke(Math.max(1, Math.round(dm.density * 1.2f)), Color.parseColor("#3B6EC4"));
                    posBtn.setBackground(pBtnBg);
                    LinearLayout.LayoutParams posLp = new LinearLayout.LayoutParams(
                            ViewGroup.LayoutParams.MATCH_PARENT, rowH);
                    posLp.topMargin = pad / 2;
                    posBtn.setOnClickListener(v -> {
                        state.save(ctx);
                        if (listener != null) listener.onOpenControlEditor(state);
                        dialog.dismiss();
                    });
                    col.addView(posBtn, posLp);
                }
            };

            btnTouch.setOnClickListener(v -> {
                subTab[0] = 0;
                rebuildSub.run();
            });
            btnPad.setOnClickListener(v -> {
                subTab[0] = 1;
                rebuildSub.run();
            });

            subRow.addView(btnTouch, tLp);
            subRow.addView(btnPad, pLp);
            rebuildSub.run();
            return;
        }

        if (tabIdx == 3) {
            TextView info = new TextView(ctx);
            info.setTextColor(Color.parseColor("#E0E0E0"));
            info.setTextSize(12.5f * spScale);
            info.setPadding(pad, pad, pad, pad);
            info.setText("Bomberman Kart (SLES_513.02)\nTarget utama: RAM 3 GB, 64-bit (arm64-v8a), GPU Mali G85 (atau setara/sedikit di bawahnya).");
            host.addView(info);
            return;
        }

        // tabIdx == 1 -> GRAPHICS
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

        addSectionHeader(ctx, leftCol, "TAMPILAN", dm, spScale);
        final TextView[] resValRef = new TextView[1];
        resValRef[0] = addSelectorRow(ctx, leftCol, "RESOLUSI RENDER", state.formatRenderResolutionLabel(ctx), rowH, pad, dm, spScale,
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
        aspectValRef[0] = addSelectorRow(ctx, leftCol, "RASIO LAYAR", ASPECT_MODES[state.aspectIdx], rowH, pad, dm, spScale,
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
        ultraValRef[0] = addSelectorRow(ctx, leftCol, "ULTRAWIDE", state.ultrawide ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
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

        addSectionHeader(ctx, leftCol, "PERFORMA", dm, spScale);
        final TextView[] vsyncValRef = new TextView[1];
        vsyncValRef[0] = addSelectorRow(ctx, leftCol, "SINKRONISASI VERTIKAL", state.vsync ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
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
        fpsCapValRef[0] = addSelectorRow(ctx, leftCol, "FRAME RATE MAKS.", state.getFpsCap() + " FPS", rowH, pad, dm, spScale,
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
        skipValRef[0] = addSelectorRow(ctx, leftCol, "LEWATI FRAME", state.frameSkip ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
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
        showFpsValRef[0] = addSelectorRow(ctx, leftCol, "PENGHITUNG FPS", state.showFps ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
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

        final TextView[] fpsPosValRef = new TextView[1];
        fpsPosValRef[0] = addSelectorRow(ctx, leftCol, "POSISI PENGHITUNG FPS", FPS_POSITIONS[state.fpsPosIdx], rowH, pad, dm, spScale,
                () -> {
                    state.fpsPosIdx = (state.fpsPosIdx + FPS_POSITIONS.length - 1) % FPS_POSITIONS.length;
                    fpsPosValRef[0].setText(FPS_POSITIONS[state.fpsPosIdx]);
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.fpsPosIdx = (state.fpsPosIdx + 1) % FPS_POSITIONS.length;
                    fpsPosValRef[0].setText(FPS_POSITIONS[state.fpsPosIdx]);
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] cpuValRef = new TextView[1];
        cpuValRef[0] = addSelectorRow(ctx, leftCol, "TAMPILKAN PENGGUNAAN CPU", state.showCpu ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
                () -> {
                    state.showCpu = !state.showCpu;
                    cpuValRef[0].setText(state.showCpu ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.showCpu = !state.showCpu;
                    cpuValRef[0].setText(state.showCpu ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        final TextView[] tempValRef = new TextView[1];
        tempValRef[0] = addSelectorRow(ctx, leftCol, "TAMPILKAN SUHU", state.showTemp ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
                () -> {
                    state.showTemp = !state.showTemp;
                    tempValRef[0].setText(state.showTemp ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                },
                () -> {
                    state.showTemp = !state.showTemp;
                    tempValRef[0].setText(state.showTemp ? "AKTIF" : "MATI");
                    applyAndNotify(ctx, state, listener);
                });

        addSectionHeader(ctx, rightCol, "KUALITAS", dm, spScale);
        final TextView[] anisoValRef = new TextView[1];
        anisoValRef[0] = addSelectorRow(ctx, rightCol, "FILTER ANISOTROPIK", ANISO_MODES[state.anisoIdx], rowH, pad, dm, spScale,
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
        aaValRef[0] = addSelectorRow(ctx, rightCol, "ANTI-ALIASING", state.antiAliasing ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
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
        bloomValRef[0] = addSelectorRow(ctx, rightCol, "BLOOM", state.bloom ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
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
        fogValRef[0] = addSelectorRow(ctx, rightCol, "KABUT", state.fog ? "AKTIF" : "MATI", rowH, pad, dm, spScale,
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
        filterValRef[0] = addSelectorRow(ctx, rightCol, "FILTER LAYAR", SCREEN_FILTERS[state.filterIdx], rowH, pad, dm, spScale,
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

    private static void addSectionHeader(Context ctx, LinearLayout parent, String label, DisplayMetrics dm, float spScale) {
        TextView tv = new TextView(ctx);
        tv.setText(label);
        tv.setTextColor(Color.parseColor("#FFB300"));
        tv.setTextSize(10.5f * spScale);
        tv.setTypeface(tv.getTypeface(), Typeface.BOLD);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = Math.max(4, Math.round(dm.density * 5));
        lp.bottomMargin = Math.max(2, Math.round(dm.density * 2.5f));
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
            float spScale,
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
        boxBg.setStroke(Math.max(1, Math.round(dm.density * 1.2f)), Color.parseColor("#2A5298"));
        box.setBackground(boxBg);

        LinearLayout.LayoutParams boxLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, rowH);
        boxLp.bottomMargin = Math.max(3, Math.round(dm.density * 3.5f));
        parent.addView(box, boxLp);

        TextView lbl = new TextView(ctx);
        lbl.setText(title);
        lbl.setTextColor(Color.WHITE);
        lbl.setTextSize(9.5f * spScale);
        lbl.setSingleLine(true);
        box.addView(lbl, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1.0f));

        int arrowW = Math.max(22, Math.min(34, Math.round(rowH * 0.72f)));
        int ctrlH = Math.max(22, rowH - 8);

        Button prevBtn = makeArrowButton(ctx, "◀", dm, spScale);
        prevBtn.setOnClickListener(v -> onPrev.run());
        box.addView(prevBtn, new LinearLayout.LayoutParams(arrowW, ctrlH));

        TextView valTv = new TextView(ctx);
        valTv.setText(initialValue);
        valTv.setTextColor(Color.WHITE);
        valTv.setTextSize(9.5f * spScale);
        valTv.setTypeface(valTv.getTypeface(), Typeface.BOLD);
        valTv.setGravity(Gravity.CENTER);
        valTv.setSingleLine(true);
        LinearLayout.LayoutParams valLp = new LinearLayout.LayoutParams(0, ctrlH, 1.1f);
        valLp.leftMargin = 3;
        valLp.rightMargin = 3;
        GradientDrawable valBg = new GradientDrawable();
        valBg.setColor(Color.parseColor("#132956"));
        valBg.setCornerRadius(dm.density * 4f);
        valTv.setBackground(valBg);
        box.addView(valTv, valLp);

        Button nextBtn = makeArrowButton(ctx, "▶", dm, spScale);
        nextBtn.setOnClickListener(v -> onNext.run());
        box.addView(nextBtn, new LinearLayout.LayoutParams(arrowW, ctrlH));

        return valTv;
    }

    private static Button makeArrowButton(Context ctx, String symbol, DisplayMetrics dm, float spScale) {
        Button b = new Button(ctx);
        b.setText(symbol);
        b.setTextColor(Color.WHITE);
        b.setTextSize(9.5f * spScale);
        b.setPadding(0, 0, 0, 0);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.parseColor("#081226"));
        bg.setCornerRadius(dm.density * 4f);
        bg.setStroke(Math.max(1, Math.round(dm.density * 1f)), Color.parseColor("#3B6EC4"));
        b.setBackground(bg);
        return b;
    }
}
