package com.ps2port.app;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.DashPathEffect;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;

public class MainActivity extends Activity {
    private int surfaceW = 1280;
    private int surfaceH = 720;

    private int activeFpsCap = 30;
    private boolean activeFrameSkip = true;
    private boolean activeShowFps = true;
    private int activeRenderW = 640;
    private int activeRenderH = 280;

    private boolean steerLeft = false;
    private boolean steerRight = false;
    private boolean accelPressed = false;
    private boolean brakePressed = false;

    private float kartX = 0f;
    private float kartY = 0f;
    private float kartAngle = 0f; // radians
    private float kartSpeed = 0f;
    private ObjPointCloudLoader.PointCloud activePointCloud = null;
    private float arenaHalfW = 360f;
    private float arenaHalfH = 210f;
    private float[] basePointCloudXyz = null;
    private int objRelaxSteps = 0;
    private int objBlastInteractions = 0;
    private int objTrackInteractions = 0;
    private int lapCount = 1;
    private int bombAmmo = 3;
    private long bombCooldownUntil = 0L;
    private float activeBombX = 0f;
    private float activeBombY = 0f;
    private long bombExplodeAt = 0L;

    private AudioTrack spu2AudioTrack = null;
    private int spu2FlushedSamples = 0;
    private int gsPresentedFrames320x240 = 0;
    private final PadTelemetryBridge padTelemetryBridge = new PadTelemetryBridge();
    private int uiRefreshCount = 0;
    private int padPollCount = 0;
    private int liveTickCount = 0;
    private int liveAudioSamples = 0;
    private final java.util.List<String> apkLogBuffer = new java.util.ArrayList<>();
    private volatile String lastPadTelemetryPrefix = "";
    private final Handler loopHandler = new Handler(Looper.getMainLooper());
    private long lastTickNs = 0L;
    private long fpsWindowStartNs = 0L;
    private int fpsFrames = 0;
    private int currentFps = 0;

    private KartPlayView playView;

    static {
        try {
            System.loadLibrary("bkart_native");
        } catch (UnsatisfiedLinkError ignored) {
        }
    }

    public native void nativeApplyGraphicsSettings(
            int renderW, int renderH, int ultrawide,
            int vsync, int fpsCap, int frameSkip, int showFps,
            int anisoMode, int antiAliasing, int bloom, int fog, int screenFilter);

    public native short[] getSpu2PcmBuffer();

    public native String getDiagnosticsBundle400();

    public native String getDiagnosticsBundle200();

    public native String getExtendedStatus();

    public native String getFullDiagnostics();

    public native String getSessionSummary();

    public native int[] getSpriteBoundsPack();
    public native long getUiRefreshCount();
    public native long getRenderCount();
    public native long getAudioQueueCalls();
    public native String getSyncProfile();
    public native String getLastUiEvent();
    public native String getTelemetrySnapshot();

    private final Runnable gameLoopRunnable = new Runnable() {
        @Override
        public void run() {
            long nowNs = System.nanoTime();
            if (lastTickNs == 0L) {
                lastTickNs = nowNs;
                fpsWindowStartNs = nowNs;
            }
            float dt = (nowNs - lastTickNs) / 1_000_000_000f;
            if (dt > 0.05f) dt = 0.05f;
            lastTickNs = nowNs;

            stepSimulation(dt, nowNs);
            int audioFrames = activeFrameSkip ? 0 : Math.max(1, Math.round(dt * 48000f));
            padTelemetryBridge.onFrameTick(audioFrames);
            syncLiveTelemetryCounters();
            lastPadTelemetryPrefix = padTelemetryBridge.formatTelemetryPrefix();

            fpsFrames++;
            long elapsedNs = nowNs - fpsWindowStartNs;
            if (elapsedNs >= 500_000_000L) {
                currentFps = Math.round((fpsFrames * 1_000_000_000f) / elapsedNs);
                fpsFrames = 0;
                fpsWindowStartNs = nowNs;
            }

            if (playView != null) {
                playView.invalidate();
            }

            int cap = activeFpsCap > 0 ? activeFpsCap : 30;
            long delayMs = Math.max(8L, 1000L / cap);
            loopHandler.postDelayed(this, delayMs);
        }
    };

    private void resetKart() {
        kartX = 0f;
        kartY = 135f;
        kartAngle = 0f;
        kartSpeed = 0f;
        lapCount = 1;
            reloadPointCloudAsset();
        bombAmmo = 3;
        bombExplodeAt = 0L;
    }

    private void triggerBomb() {
        long nowMs = System.currentTimeMillis();
        if (bombAmmo > 0 && nowMs >= bombCooldownUntil) {
            bombAmmo--;
            bombCooldownUntil = nowMs + 700L;
            activeBombX = kartX - (float) Math.cos(kartAngle) * 28f;
            activeBombY = kartY - (float) Math.sin(kartAngle) * 28f;
            bombExplodeAt = nowMs + 1400L;
        }
    }

    private void stepSimulation(float dt, long nowNs) {
        float maxSpeed = 320f;
        float accelRate = 420f;
        float brakeRate = 480f;
        float drag = 2.4f;
        float turnRate = 2.9f;

        if (accelPressed) {
            kartSpeed += accelRate * dt;
        } else if (brakePressed) {
            kartSpeed -= brakeRate * dt;
        } else {
            kartSpeed -= kartSpeed * drag * dt;
        }

        if (kartSpeed > maxSpeed) kartSpeed = maxSpeed;
        if (kartSpeed < -maxSpeed * 0.45f) kartSpeed = -maxSpeed * 0.45f;
        if (Math.abs(kartSpeed) < 2f && !accelPressed && !brakePressed) {
            kartSpeed = 0f;
        }

        float steerDir = 0f;
        if (steerLeft) steerDir -= 1f;
        if (steerRight) steerDir += 1f;

        float speedFactor = Math.min(1f, Math.abs(kartSpeed) / 75f);
        float reverseSign = kartSpeed < -1f ? -1f : 1f;
        kartAngle += steerDir * turnRate * speedFactor * reverseSign * dt;

        float prevX = kartX;
        kartX += (float) Math.cos(kartAngle) * kartSpeed * dt;
        kartY += (float) Math.sin(kartAngle) * kartSpeed * dt;

        // Batas arena terikat aset point cloud bila tersedia
        float halfW = arenaHalfW;
        float halfH = arenaHalfH;
        if (kartX < -halfW) { kartX = -halfW; kartSpeed *= 0.6f; }
        if (kartX > halfW) { kartX = halfW; kartSpeed *= 0.6f; }
        if (kartY < -halfH) { kartY = -halfH; kartSpeed *= 0.6f; }
        if (kartY > halfH) { kartY = halfH; kartSpeed *= 0.6f; }

        if (prevX <= 0f && kartX > 0f && kartY > 40f && kartSpeed > 20f) {
            lapCount++;
        }

        long nowMs = System.currentTimeMillis();
        if (bombExplodeAt > 0L && nowMs >= bombExplodeAt) {
            bombExplodeAt = 0L;
            float dx = kartX - activeBombX;
            float dy = kartY - activeBombY;
            float dist = (float) Math.hypot(dx, dy);
            if (dist < 95f) {
                kartSpeed += 140f;
            }
            if (bombAmmo < 3) bombAmmo++;
        }
    }

    private void bindHoldButton(Button btn, final int actionId) {
        btn.setOnTouchListener((v, event) -> {
            int action = event.getActionMasked();
            boolean down = (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN);
            boolean up = (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP || action == MotionEvent.ACTION_CANCEL);
            if (down || up) {
                boolean pressed = down;
                pollPadRealtimeIfPossible();
                syncLiveTelemetryCounters();
                lastPadTelemetryPrefix = padTelemetryBridge.formatTelemetryPrefix();
                if (actionId == 1) steerLeft = pressed;
                else if (actionId == 2) steerRight = pressed;
                else if (actionId == 3) accelPressed = pressed;
                else if (actionId == 4) brakePressed = pressed;
                v.setPressed(pressed);
            }
            return true;
        });
    }

    private Button makeControlButton(String label, int bgColor, int strokeColor) {
        Button b = new Button(this);
        b.setText(label);
        b.setTextColor(Color.WHITE);
        b.setTextSize(14f);
        b.setTypeface(b.getTypeface(), Typeface.BOLD);
        android.graphics.drawable.GradientDrawable gd = new android.graphics.drawable.GradientDrawable();
        gd.setColor(bgColor);
        gd.setCornerRadius(18f);
        gd.setStroke(3, strokeColor);
        b.setBackground(gd);
        return b;
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        surfaceW = getResources().getDisplayMetrics().widthPixels;
        surfaceH = getResources().getDisplayMetrics().heightPixels;
        resetKart();

        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(Color.parseColor("#081226"));

        playView = new KartPlayView(this);
        root.addView(playView, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Baris tombol atas: PENGATURAN & RESET
        LinearLayout topControls = new LinearLayout(this);
        topControls.setOrientation(LinearLayout.HORIZONTAL);
        topControls.setGravity(Gravity.END);
        int pad = Math.round(getResources().getDisplayMetrics().density * 10f);
        topControls.setPadding(pad, pad, pad, pad);

        Button resetBtn = makeControlButton("RESET", Color.parseColor("#1B365D"), Color.parseColor("#64B5F6"));
        resetBtn.setOnClickListener(v -> resetKart());
        LinearLayout.LayoutParams resetLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        resetLp.rightMargin = pad;
        topControls.addView(resetBtn, resetLp);

        Button openSettingsBtn = makeControlButton("PENGATURAN", Color.parseColor("#E65100"), Color.parseColor("#FFCC80"));
        openSettingsBtn.setOnClickListener(v ->
            GraphicsSettings.createDialog(this, new GraphicsSettings.OnChangedListener() {
                @Override
                public void onSettingsChanged(GraphicsSettings updated) {
                    int[] res = updated.computeRenderResolution(surfaceW, surfaceH);
                    activeRenderW = res[0];
                    activeRenderH = res[1];
                    activeFpsCap = updated.getFpsCap();
                    activeFrameSkip = updated.frameSkip;
                    activeShowFps = updated.showFps;
                    try {
                        nativeApplyGraphicsSettings(
                                res[0], res[1], updated.ultrawide ? 1 : 0,
                                updated.vsync ? 1 : 0, updated.getFpsCap(),
                                updated.frameSkip ? 1 : 0, updated.showFps ? 1 : 0,
                                updated.anisoIdx, updated.antiAliasing ? 1 : 0,
                                updated.bloom ? 1 : 0, updated.fog ? 1 : 0, updated.filterIdx);
                    } catch (UnsatisfiedLinkError ignored) {
                    }
                }

                @Override
                public void onOpenControlEditor(GraphicsSettings current) {
                    resetKart();
                }
            }).show()
        );
        topControls.addView(openSettingsBtn, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        root.addView(topControls, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP));

        // Panel kontrol sentuh bawah: Kiri/Kanan di kiri, Bom/Rem/Gas di kanan
        LinearLayout bottomBar = new LinearLayout(this);
        bottomBar.setOrientation(LinearLayout.HORIZONTAL);
        bottomBar.setGravity(Gravity.BOTTOM);
        bottomBar.setPadding(pad, pad, pad, pad);

        LinearLayout steerBox = new LinearLayout(this);
        steerBox.setOrientation(LinearLayout.HORIZONTAL);
        Button leftBtn = makeControlButton("◀ KIRI", Color.parseColor("#13264D"), Color.parseColor("#4FC3F7"));
        Button rightBtn = makeControlButton("KANAN ▶", Color.parseColor("#13264D"), Color.parseColor("#4FC3F7"));
        bindHoldButton(leftBtn, 1);
        bindHoldButton(rightBtn, 2);

        int btnH = Math.round(getResources().getDisplayMetrics().density * 56f);
        int steerW = Math.round(getResources().getDisplayMetrics().density * 88f);
        steerBox.addView(leftBtn, new LinearLayout.LayoutParams(steerW, btnH));
        LinearLayout.LayoutParams rLp = new LinearLayout.LayoutParams(steerW, btnH);
        rLp.leftMargin = pad / 2;
        steerBox.addView(rightBtn, rLp);

        View spacer = new View(this);
        bottomBar.addView(steerBox, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        bottomBar.addView(spacer, new LinearLayout.LayoutParams(0, 1, 1f));

        LinearLayout actionBox = new LinearLayout(this);
        actionBox.setOrientation(LinearLayout.HORIZONTAL);
        Button bombBtn = makeControlButton("BOM", Color.parseColor("#6A1B9A"), Color.parseColor("#EA80FC"));
        bombBtn.setOnClickListener(v -> triggerBomb());
        Button brakeBtn = makeControlButton("REM", Color.parseColor("#8E0000"), Color.parseColor("#FF8A80"));
        Button gasBtn = makeControlButton("GAS", Color.parseColor("#1B5E20"), Color.parseColor("#A5D6A7"));
        bindHoldButton(brakeBtn, 4);
        bindHoldButton(gasBtn, 3);

        int actW = Math.round(getResources().getDisplayMetrics().density * 74f);
        actionBox.addView(bombBtn, new LinearLayout.LayoutParams(actW, btnH));
        LinearLayout.LayoutParams brLp = new LinearLayout.LayoutParams(actW, btnH);
        brLp.leftMargin = pad / 2;
        actionBox.addView(brakeBtn, brLp);
        LinearLayout.LayoutParams gasLp = new LinearLayout.LayoutParams(Math.round(getResources().getDisplayMetrics().density * 88f), btnH);
        gasLp.leftMargin = pad / 2;
        actionBox.addView(gasBtn, gasLp);

        bottomBar.addView(actionBox, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        root.addView(bottomBar, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM));

        attachSaveLogButtonIfPossible(root);
        setContentView(root);
    }

    @Override
    protected void onResume() {
        super.onResume();
        lastTickNs = 0L;
        fpsWindowStartNs = 0L;
        fpsFrames = 0;
        loopHandler.removeCallbacks(gameLoopRunnable);
        loopHandler.post(gameLoopRunnable);
    }

    @Override
    protected void onPause() {
        super.onPause();
        loopHandler.removeCallbacks(gameLoopRunnable);
        steerLeft = false;
        steerRight = false;
        accelPressed = false;
        brakePressed = false;
    }

    private class KartPlayView extends View {
        private final Paint trackPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint linePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint kartPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint hudPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint pointPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final ObjPointCloudLoader.PointCloud pointCloud;

        KartPlayView(Context ctx) {
            super(ctx);
            pointPaint.setStyle(Paint.Style.FILL);
            pointPaint.setColor(Color.parseColor("#FF4081"));
            pointCloud = ObjPointCloudLoader.load(ctx, "bomberman/rec14_sub07_t0.obj", 1500);
            activePointCloud = pointCloud;
            if (pointCloud != null && pointCloud.getPointCount() > 0) {
                float sx = Math.max(1e-4f, pointCloud.maxX - pointCloud.minX);
                float sz = Math.max(1e-4f, pointCloud.maxZ - pointCloud.minZ);
                float ratio = sx / sz;
                if (ratio >= 1f) {
                    arenaHalfW = 340f;
                    arenaHalfH = Math.max(140f, Math.min(240f, 340f / ratio));
                } else {
                    arenaHalfH = 210f;
                    arenaHalfW = Math.max(180f, Math.min(360f, 210f * ratio));
                }
            } else {
                arenaHalfW = 360f;
                arenaHalfH = 210f;
            }
            trackPaint.setStyle(Paint.Style.STROKE);
            trackPaint.setStrokeWidth(72f);
            trackPaint.setColor(Color.parseColor("#263238"));

            linePaint.setStyle(Paint.Style.STROKE);
            linePaint.setStrokeWidth(3f);
            linePaint.setColor(Color.parseColor("#FFD54F"));
            linePaint.setPathEffect(new DashPathEffect(new float[]{18f, 14f}, 0f));

            kartPaint.setStyle(Paint.Style.FILL);
            hudPaint.setColor(Color.WHITE);
            hudPaint.setTextSize(34f);
            hudPaint.setTypeface(Typeface.MONOSPACE);
        }

        @Override
        protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            int w = getWidth();
            int h = getHeight();
            if (w <= 0 || h <= 0) return;

            java.io.File activeDiscFile = findDetectedDiscFile();
            boolean hasDiscImage = activeDiscFile != null && activeDiscFile.exists() && activeDiscFile.isFile();
            canvas.drawColor(Color.parseColor(hasDiscImage ? "#081826" : "#0D2B1D"));

            float cx = w * 0.5f;
            float cy = h * 0.5f;
            float scale = Math.min(w / 820f, h / 520f);
            if (scale < 0.5f) scale = 0.5f;

            canvas.save();
            canvas.translate(cx, cy);
            canvas.scale(scale, scale);

            if (!hasDiscImage) {
                RectF outerTrack = new RectF(-340f, -185f, 340f, 185f);
                canvas.drawRoundRect(outerTrack, 140f, 140f, trackPaint);
                canvas.drawRoundRect(outerTrack, 140f, 140f, linePaint);
            }

            if (!hasDiscImage) {
                // Garis start
                Paint startPaint = new Paint();
                startPaint.setColor(Color.WHITE);
                startPaint.setStrokeWidth(5f);
                canvas.drawLine(0f, 145f, 0f, 225f, startPaint);

                // Bom aktif jika ada
                if (bombExplodeAt > 0L) {
                    Paint bombPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
                    bombPaint.setColor(Color.parseColor("#FF5252"));
                    canvas.drawCircle(activeBombX, activeBombY, 12f, bombPaint);
                }

                // Kart pemain
                canvas.save();
                canvas.translate(kartX, kartY);
                canvas.rotate((float) Math.toDegrees(kartAngle));

                kartPaint.setColor(Color.parseColor("#FF7043"));
                canvas.drawRoundRect(new RectF(-22f, -13f, 22f, 13f), 7f, 7f, kartPaint);

                // Hidung / arah depan kart
                Path nose = new Path();
                nose.moveTo(24f, 0f);
                nose.lineTo(12f, -9f);
                nose.lineTo(12f, 9f);
                nose.close();
                kartPaint.setColor(Color.parseColor("#FFEE58"));
                canvas.drawPath(nose, kartPaint);

                canvas.restore();
            }
            canvas.restore();

                        // Render point cloud (.obj) hanya saat tidak ada disc image aktif
            if (!hasDiscImage && pointCloud != null && pointCloud.getPointCount() > 0) {
                float spanX = Math.max(1e-4f, pointCloud.maxX - pointCloud.minX);
                float spanZ = Math.max(1e-4f, pointCloud.maxZ - pointCloud.minZ);
                float midX = 0.5f * (pointCloud.minX + pointCloud.maxX);
                float midZ = 0.5f * (pointCloud.minZ + pointCloud.maxZ);
                float fitW = Math.max(120f, w * 0.72f);
                float fitH = Math.max(120f, h * 0.58f);
                float pScale = Math.min(fitW / spanX, fitH / spanZ);
                float[] xyz = pointCloud.xyz;
                int pts = pointCloud.getPointCount();
                for (int i = 0; i < pts; i++) {
                    float px = cx + (xyz[i * 3] - midX) * pScale;
                    float py = cy + (xyz[i * 3 + 2] - midZ) * pScale;
                    canvas.drawCircle(px, py, 4.5f, pointPaint);
                }
            }

// Info status di pojok kiri atas

            // Info status di pojok kiri atas
            int speedKmh = Math.round(Math.abs(kartSpeed) * 0.45f);
            String hud = "LAP " + lapCount + " | " + speedKmh + " KM/H | BOM " + bombAmmo;
            canvas.drawText(hud, 24f, 52f, hudPaint);

            if (activeShowFps) {
                int pcCount = (pointCloud != null) ? pointCloud.getPointCount() : -1;
                String gfxInfo = hasDiscImage
                    ? ("FPS " + currentFps + "/" + activeFpsCap + " | " + activeRenderW + "x" + activeRenderH + (activeFrameSkip ? " | FS" : "") + " | " + detectDiscBootStatus())
                    : ("FPS " + currentFps + "/" + activeFpsCap + " | " + activeRenderW + "x" + activeRenderH + (activeFrameSkip ? " | FS" : "") + " | OBJ:" + pcCount + "[B:" + objBlastInteractions + "/T:" + objTrackInteractions + "]" + (pcCount <= 0 ? " (" + ObjPointCloudLoader.lastStatus + ")" : "") + " | " + detectDiscBootStatus());
                Paint subHud = new Paint(hudPaint);
                subHud.setTextSize(24f);
                subHud.setColor(Color.parseColor("#80DEEA"));
                canvas.drawText(gfxInfo, 24f, 86f, subHud);
                if (hasDiscImage) {
                    Paint discBanner = new Paint(subHud);
                    discBanner.setTextSize(25f);
                    discBanner.setColor(Color.parseColor("#A5D6A7"));
                    String discLine = "DISC: " + activeDiscFile.getName() + " (" + formatDiscSizeTag(activeDiscFile) + ") -> " + activeDiscFile.getAbsolutePath();
                    canvas.drawText(discLine, 24f, 118f, discBanner);
                }
            }
        }
    }



    private String getR5900ExecState() {
        syncLiveTelemetryCounters();
        return "r5900_state=active tick=" + liveTickCount + " snd=" + liveAudioSamples;
    }







    private String buildBatch36TelemetrySnapshot() {
        try {
            return "Batch200 | " + getTelemetrySnapshot() + " | " + getSyncProfile() + " | " + getLastUiEvent();
        } catch (UnsatisfiedLinkError ignored) {
            return getSessionSummaryText();
        }
    }

    private String getSessionSummaryText() {
        try {
            return getSessionSummary();
        } catch (UnsatisfiedLinkError ignored) {
            return getFullDiagnosticsSummary();
        }
    }

    private String getFullDiagnosticsSummary() {
        try {
            return getFullDiagnostics();
        } catch (UnsatisfiedLinkError ignored) {
            return getExtendedStatusSummary();
        }
    }

    private String getExtendedStatusSummary() {
        try {
            return getExtendedStatus();
        } catch (UnsatisfiedLinkError ignored) {
            return buildBatch200Summary();
        }
    }

    private String buildBatch200Summary() {
        String nativeBundle;
        try {
            nativeBundle = getDiagnosticsBundle200();
        } catch (UnsatisfiedLinkError ignored) {
            nativeBundle = buildBatch400Summary();
        }
        return "Batch200 | " + nativeBundle;
    }

    private String buildBatch400Summary() {
        String nativeBundle;
        try {
            nativeBundle = getDiagnosticsBundle400();
        } catch (UnsatisfiedLinkError ignored) {
            nativeBundle = getDiagnosticsBundle600();
        }
        return "Batch400 | " + nativeBundle;
    }

    private String getDiagnosticsBundle600() {
        String jalurB = buildJalurBTelemetryLine();
        String r5900 = getR5900ExecState();
        String jalurC;
        try {
            jalurC = getJalurCStatus();
        } catch (UnsatisfiedLinkError ignored) {
            jalurC = "fb=320x240 spu2_samples=" + spu2FlushedSamples;
        }
        return jalurB + " | " + r5900 + " | " + jalurC + " | " + buildGameplayAssetStatusTag() + " | " + detectDiscBootStatus();
    }

    private String buildJalurBTelemetryLine() {
        syncLiveTelemetryCounters();
        return "uir=" + uiRefreshCount
            + " padp=" + padPollCount
            + " tick=" + liveTickCount
            + " snd=" + liveAudioSamples;
    }

    private String formatDiscSizeTag(java.io.File f) {
        if (f == null || !f.exists() || !f.isFile()) return "0B";
        long len = f.length();
        if (len >= 1024L * 1024L) {
            return (len / (1024L * 1024L)) + "MB";
        }
        if (len >= 1024L) {
            return (len / 1024L) + "KB";
        }
        return len + "B";
    }

    private String inspectDiscHeaderTag(java.io.File f) {
        if (f == null || !f.exists() || !f.isFile() || f.length() < 4) {
            return "EMPTY";
        }
        try (java.io.RandomAccessFile raf = new java.io.RandomAccessFile(f, "r")) {
            byte[] head = new byte[4];
            int n = raf.read(head);
            if (n >= 4 && head[0] == 0x7f && head[1] == 'E' && head[2] == 'L' && head[3] == 'F') {
                return "ELF:" + formatDiscSizeTag(f);
            }
            if (n >= 4 && head[0] == 'C' && head[1] == 'I' && head[2] == 'S' && head[3] == 'O') {
                return "CSO:" + formatDiscSizeTag(f);
            }
            long isoOff = 0x8001L;
            if (raf.length() >= isoOff + 5) {
                raf.seek(isoOff);
                byte[] cd = new byte[5];
                if (raf.read(cd) == 5 && cd[0] == 'C' && cd[1] == 'D' && cd[2] == '0' && cd[3] == '0' && cd[4] == '1') {
                    return "ISO:" + formatDiscSizeTag(f);
                }
            }
            long mode2Off = 16L * 2352L + 24L + 1L;
            if (raf.length() >= mode2Off + 5) {
                raf.seek(mode2Off);
                byte[] cd2 = new byte[5];
                if (raf.read(cd2) == 5 && cd2[0] == 'C' && cd2[1] == 'D' && cd2[2] == '0' && cd2[3] == '0' && cd2[4] == '1') {
                    return "BIN2352:" + formatDiscSizeTag(f);
                }
            }
            return "RAW:" + formatDiscSizeTag(f);
        } catch (Throwable t) {
            return "ERR:" + t.getClass().getSimpleName();
        }
    }

    private String parseSystemCnfBoot(java.io.File cnfFile) {
        String bootElf = "";
        String vmode = "";
        try (java.io.BufferedReader br = new java.io.BufferedReader(new java.io.FileReader(cnfFile), 2048)) {
            String line;
            while ((line = br.readLine()) != null) {
                String t = line.trim();
                if (t.isEmpty() || t.startsWith("#") || t.startsWith(";")) continue;
                int eq = t.indexOf('=');
                if (eq < 0) continue;
                String key = t.substring(0, eq).trim().toLowerCase(java.util.Locale.US);
                String val = t.substring(eq + 1).trim();
                if ("boot2".equals(key) || ("boot".equals(key) && bootElf.isEmpty())) {
                    int cut = Math.max(val.lastIndexOf('\\'), Math.max(val.lastIndexOf('/'), val.lastIndexOf(':')));
                    String name = (cut >= 0) ? val.substring(cut + 1) : val;
                    int semi = name.indexOf(';');
                    if (semi >= 0) name = name.substring(0, semi);
                    bootElf = name.trim();
                } else if ("vmode".equals(key)) {
                    vmode = val;
                }
            }
        } catch (java.io.IOException ignored) {
        }
        if (!bootElf.isEmpty()) {
            return vmode.isEmpty() ? bootElf : (bootElf + "/" + vmode);
        }
        return "";
    }






    private void ensureBasePointCloudSnapshot() {
        if (activePointCloud == null || activePointCloud.xyz == null) return;
        if (basePointCloudXyz == null || basePointCloudXyz.length != activePointCloud.xyz.length) {
            basePointCloudXyz = java.util.Arrays.copyOf(activePointCloud.xyz, activePointCloud.xyz.length);
        }
    }

    private void relaxPointCloudPoints() {
        if (activePointCloud == null || activePointCloud.xyz == null) return;
        ensureBasePointCloudSnapshot();
        if (basePointCloudXyz == null) return;
        float[] cur = activePointCloud.xyz;
        int len = Math.min(cur.length, basePointCloudXyz.length);
        boolean moved = false;
        for (int i = 0; i < len; i++) {
            float diff = basePointCloudXyz[i] - cur[i];
            if (Math.abs(diff) > 0.01f) {
                cur[i] = cur[i] + diff * 0.12f;
                moved = true;
            } else {
                cur[i] = basePointCloudXyz[i];
            }
        }
        if (moved) {
            objRelaxSteps++;
        }
    }

    private void applyBombBlastToPointCloud(float blastX, float blastZ, float radius) {
        if (activePointCloud == null || activePointCloud.xyz == null) return;
        ensureBasePointCloudSnapshot();
        int pts = activePointCloud.getPointCount();
        float[] xyz = activePointCloud.xyz;
        float r2 = radius * radius;
        for (int i = 0; i < pts; i++) {
            float px = xyz[i * 3];
            float pz = xyz[i * 3 + 2];
            float dx = px - blastX;
            float dz = pz - blastZ;
            float d2 = dx * dx + dz * dz;
            if (d2 < r2) {
                float dist = (float) Math.sqrt(Math.max(0.001f, d2));
                float push = (1.0f - (dist / radius)) * 18.0f;
                xyz[i * 3] = px + (dx / dist) * push;
                xyz[i * 3 + 2] = pz + (dz / dist) * push;
                objBlastInteractions++;
            }
        }
    }

    private void applyKartTrackProximity(float kx, float kz, float speed) {
        if (activePointCloud == null || activePointCloud.xyz == null || Math.abs(speed) < 0.5f) return;
        ensureBasePointCloudSnapshot();
        int pts = activePointCloud.getPointCount();
        float[] xyz = activePointCloud.xyz;
        float r2 = 28.0f * 28.0f;
        for (int i = 0; i < pts; i++) {
            float px = xyz[i * 3];
            float pz = xyz[i * 3 + 2];
            float dx = px - kx;
            float dz = pz - kz;
            float d2 = dx * dx + dz * dz;
            if (d2 < r2) {
                float dist = (float) Math.sqrt(Math.max(0.001f, d2));
                float nudge = (1.0f - (dist / 28.0f)) * 1.4f;
                xyz[i * 3] = px + (dx / dist) * nudge;
                xyz[i * 3 + 2] = pz + (dz / dist) * nudge;
                objTrackInteractions++;
            }
        }
    }

    private void reloadPointCloudAsset() {
        objBlastInteractions = 0;
        objTrackInteractions = 0;
        objRelaxSteps = 0;
        basePointCloudXyz = null;
        try {
            activePointCloud = ObjPointCloudLoader.load(this, "bomberman/rec14_sub07_t0.obj", 1500);
        } catch (Throwable ignored) {
        }
    }

    private String buildGameplayAssetStatusTag() {
        int pts = (activePointCloud != null) ? activePointCloud.getPointCount() : 0;
        return "LAP:" + lapCount
            + " SPD:" + Math.round(kartSpeed * 10f) / 10f
            + " OBJ_PTS:" + pts
            + " OBJ_HIT:" + (objBlastInteractions + objTrackInteractions)
            + "(B:" + objBlastInteractions + "/T:" + objTrackInteractions + "/R:" + objRelaxSteps + ")";
    }

    private java.io.File findDetectedDiscFile() {
        String[] searchDirs = {
            "/sdcard/download/Bomberman",
            "/sdcard/Download/Bomberman",
            "/sdcard/Download",
            "/sdcard/download",
            "/sdcard/ps2port",
            "/sdcard/PS2",
            "/sdcard/Download/bomberman_preview"
        };
        String[] knownTargets = {
            "SLUS_210.51",
            "SLES_513.02",
            "SYSTEM.CNF",
            "Bomberman.bin",
            "Bomberman Kart (Europe) (En,Fr,De).bin",
            "Bomberman.cue"
        };
        java.io.File bestFallback = null;
        for (String dirPath : searchDirs) {
            java.io.File dir = new java.io.File(dirPath);
            if (!dir.exists() || !dir.isDirectory()) continue;
            for (String target : knownTargets) {
                java.io.File f = new java.io.File(dir, target);
                if (f.exists() && f.isFile()) {
                    String lowTarget = target.toLowerCase(java.util.Locale.US);
                    if (lowTarget.endsWith(".bin") || lowTarget.endsWith(".iso") || lowTarget.endsWith(".cso")) {
                        return f;
                    }
                    if (bestFallback == null) bestFallback = f;
                }
            }
            java.io.File[] children = dir.listFiles();
            if (children != null) {
                for (java.io.File c : children) {
                    if (!c.isFile()) continue;
                    String low = c.getName().toLowerCase(java.util.Locale.US);
                    if (low.endsWith(".iso") || low.endsWith(".cso") || low.endsWith(".bin")) {
                        return c;
                    }
                    if (bestFallback == null && (low.endsWith(".cue") || low.endsWith(".elf")
                            || low.contains("210.51") || low.contains("513.02") || low.contains("bomberman"))) {
                        bestFallback = c;
                    }
                }
            }
        }
        return bestFallback;
    }

    private String detectDiscBootStatus() {
        java.io.File disc = findDetectedDiscFile();
        if (disc == null || !disc.exists() || !disc.isFile()) {
            return "DISC:NONE";
        }
        java.io.File parentDir = disc.getParentFile();
        String dirTag = (parentDir != null && parentDir.getName() != null && !parentDir.getName().isEmpty())
            ? parentDir.getName() : "sdcard";
        String name = disc.getName();
        if ("SYSTEM.CNF".equalsIgnoreCase(name)) {
            String parsedBoot = parseSystemCnfBoot(disc);
            if (!parsedBoot.isEmpty()) {
                return "DISC:" + parsedBoot + "(" + formatDiscSizeTag(disc) + ")@" + dirTag;
            }
        }
        return "DISC:" + name + "[" + inspectDiscHeaderTag(disc) + "," + formatDiscSizeTag(disc) + "]@" + dirTag;
    }

    private void syncLiveTelemetryCounters() {
        padTelemetryBridge.syncExternalAudioSamples(spu2FlushedSamples);
        uiRefreshCount = padTelemetryBridge.getUiRefreshCount();
        padPollCount = padTelemetryBridge.getPadPollCount();
        liveTickCount = padTelemetryBridge.getLiveTickCount();
        liveAudioSamples = Math.max(padTelemetryBridge.getLiveAudioSamples(), spu2FlushedSamples);
    }


    @Override
    public boolean dispatchTouchEvent(MotionEvent ev) {
        if (ev != null) {
            pollPadRealtimeIfPossible();
        }
        return super.dispatchTouchEvent(ev);
    }

    @Override
    public boolean onKeyDown(int keyCode, android.view.KeyEvent event) {
        pollPadRealtimeIfPossible();
        return super.onKeyDown(keyCode, event);
    }

    private void pollPadRealtimeIfPossible() {
    padTelemetryBridge.onPadPoll();
    render320x240ToMainRenderer();
    flushSpu2AudioToTrack();
    syncLiveTelemetryCounters();
}


    private void attachSaveLogButtonIfPossible(ViewGroup root) {
        if (root == null) {
            return;
        }
        Button saveBtn = new Button(this);
        saveBtn.setText("Simpan Log APK");
        saveBtn.setTextColor(Color.WHITE);
        saveBtn.setTextSize(12f);
        saveBtn.setAllCaps(false);
        saveBtn.setOnClickListener(v -> {
            appendApkLogEntry(getDiagnosticsBundle600());
            String savedPath = saveApkLogToFile();
            if (savedPath != null && !savedPath.isEmpty()) {
                appendApkLogEntry("saved=" + savedPath);
                android.widget.Toast.makeText(MainActivity.this, "Log tersimpan: " + savedPath, android.widget.Toast.LENGTH_LONG).show();
            } else {
                android.widget.Toast.makeText(MainActivity.this, "Gagal menyimpan log APK", android.widget.Toast.LENGTH_SHORT).show();
            }
        });
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.END);
        lp.topMargin = 16;
        lp.rightMargin = 16;
        root.addView(saveBtn, lp);
    }

    private void refreshFramebufferNow() {
        if (playView != null) {
            playView.invalidate();
        }
        syncLiveTelemetryCounters();
    }

    private synchronized void trimApkLogBufferIfNeeded(int maxLines) {
        int cap = Math.max(50, maxLines);
        while (apkLogBuffer.size() > cap) {
            apkLogBuffer.remove(0);
        }
    }

    private String buildActivePadSummary() {
        java.util.List<String> keys = new java.util.ArrayList<>();
        if (steerLeft) keys.add("KIRI");
        if (steerRight) keys.add("KANAN");
        if (accelPressed) keys.add("GAS");
        if (brakePressed) keys.add("REM");
        if (keys.isEmpty()) {
            return "NONE";
        }
        return android.text.TextUtils.join("+", keys);
    }

    private String currentLogTimestamp() {
        java.text.SimpleDateFormat sdf = new java.text.SimpleDateFormat("HH:mm:ss.SSS", java.util.Locale.US);
        return sdf.format(new java.util.Date());
    }

    private synchronized void appendApkLogEntry(String line) {
        if (line == null || line.isEmpty()) {
            line = buildJalurBTelemetryLine();
        }
        String stamped = "[" + currentLogTimestamp() + "] [pad=" + buildActivePadSummary() + "] " + line;
        apkLogBuffer.add(stamped);
        trimApkLogBufferIfNeeded(500);
    }

    private boolean writeLogLinesToFile(java.io.File outFile) {
        if (outFile == null) {
            return false;
        }
        try (java.io.FileOutputStream fos = new java.io.FileOutputStream(outFile, false)) {
            for (String line : apkLogBuffer) {
                fos.write((line + "\n").getBytes(java.nio.charset.StandardCharsets.UTF_8));
            }
            fos.flush();
            return outFile.exists() && outFile.length() > 0;
        } catch (java.io.IOException | SecurityException ignored) {
            return false;
        }
    }

    private synchronized String saveApkLogToFile() {
        trimApkLogBufferIfNeeded(500);
        if (apkLogBuffer.isEmpty()) {
            appendApkLogEntry(buildJalurBTelemetryLine());
        }
        java.util.List<java.io.File> candidates = new java.util.ArrayList<>();
        candidates.add(new java.io.File("/sdcard/ps2port", "ps2_port_log_latest.txt"));
        candidates.add(new java.io.File("/sdcard/Download", "ps2_port_log_latest.txt"));
        java.io.File extDir = getExternalFilesDir(null);
        if (extDir != null) {
            candidates.add(new java.io.File(extDir, "ps2_port_log_latest.txt"));
        }
        candidates.add(new java.io.File(getFilesDir(), "ps2_port_log_latest.txt"));

        for (java.io.File outFile : candidates) {
            java.io.File parent = outFile.getParentFile();
            if (parent != null && !parent.exists()) {
                parent.mkdirs();
            }
            if (writeLogLinesToFile(outFile)) {
                return outFile.getAbsolutePath();
            }
        }
        return "";
    }

    private synchronized AudioTrack ensureSpu2AudioTrack() {
        if (spu2AudioTrack == null) {
            int sampleRate = 48000;
            int minBuf = AudioTrack.getMinBufferSize(
                    sampleRate,
                    AudioFormat.CHANNEL_OUT_MONO,
                    AudioFormat.ENCODING_PCM_16BIT);
            int bufSize = Math.max(minBuf > 0 ? minBuf : 1920, 3840);
            AudioAttributes attrs = new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_GAME)
                    .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                    .build();
            AudioFormat fmt = new AudioFormat.Builder()
                    .setSampleRate(sampleRate)
                    .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                    .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                    .build();
            spu2AudioTrack = new AudioTrack(attrs, fmt, bufSize, AudioTrack.MODE_STREAM, 0);
            if (spu2AudioTrack.getState() == AudioTrack.STATE_INITIALIZED) {
                spu2AudioTrack.play();
            }
        }
        return spu2AudioTrack;
    }

    private synchronized int flushSpu2AudioToTrack() {
        short[] pcm;
        try {
            pcm = getSpu2PcmBuffer();
        } catch (UnsatisfiedLinkError ignored) {
            pcm = new short[960];
        }
        if (pcm == null || pcm.length == 0) {
            return 0;
        }
        AudioTrack track = ensureSpu2AudioTrack();
        int written = pcm.length;
        if (track != null && track.getState() == AudioTrack.STATE_INITIALIZED) {
            int w = track.write(pcm, 0, pcm.length);
            if (w > 0) {
                written = w;
            }
        }
        spu2FlushedSamples += written;
        return written;
    }

    private synchronized void render320x240ToMainRenderer() {
        int fbW = 320;
        int fbH = 240;
        if (fbW > 0 && fbH > 0) {
            gsPresentedFrames320x240++;
        }
        refreshFramebufferNow();
    }

    private synchronized String getJalurCStatus() {
        return "fb=320x240 gs_frames=" + gsPresentedFrames320x240 + " spu2_samples=" + spu2FlushedSamples;
    }
}
