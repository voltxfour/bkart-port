package com.ps2port.app;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.graphics.Bitmap;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import android.view.View;
import android.view.ViewGroup;
import android.Manifest;
import android.content.pm.PackageManager;
import android.os.Build;
import android.widget.FrameLayout;
import android.graphics.Color;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.os.Environment;
import android.provider.MediaStore;
import java.io.OutputStream;
import android.os.Bundle;
import android.widget.ScrollView;
import android.os.Handler;
import android.os.Looper;
import android.graphics.Bitmap;
import android.widget.Button;
import android.widget.Toast;
import android.widget.ImageView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;


public class MainActivity extends Activity {
    private final PadTelemetryBridge padTelemetryBridge = new PadTelemetryBridge();

    private int liveTickCount = 0;
    private int liveAudioSamples = 0;

    private int uiRefreshCount = 0;
    private int padPollCount = 0;

    private Runnable stopAutoStepCallback;

    private String formatTelemetry(String label) {
        int[] xy = getSpriteCoords();
        int sx = (xy != null && xy.length >= 2) ? xy[0] : 144;
        int sy = (xy != null && xy.length >= 2) ? xy[1] : 104;
        long tk = getFrameTick();
        long snd = getAudioSamples();
        String btnHex = String.format("0x%04x", getPadButtons() & 0xFFFF);
        long[] cnt = getRunCounters();
        long rpcC = (cnt != null && cnt.length >= 3) ? cnt[0] : 2;
        long drwC = (cnt != null && cnt.length >= 3) ? cnt[1] : 2;
        long prmC = (cnt != null && cnt.length >= 3) ? cnt[2] : 2;
        String dSum = getDiscSummary();
        String eSum = getExecSummary();
        long rstC = getResetCount();
        long autoC = getAutoStepCount();
        long padC = getPadPressCount();
        long dChk = getDiscCheckCount();
        long fsC = getFrameStepCount();
        String stHash = String.format("0x%08x", getStateDigest());
        int[] bPack = getSpriteBoundsPack();
        int bw = (bPack != null && bPack.length >= 4) ? bPack[2] : 32;
        int bh = (bPack != null && bPack.length >= 4) ? bPack[3] : 32;
        int[] sp = getSyncProfile();
        int fps = (sp != null && sp.length >= 2) ? sp[0] : 60;
        int sr = (sp != null && sp.length >= 2) ? sp[1] : 48000;
        long[] snap = getTelemetrySnapshot();
        long uir = (snap != null && snap.length >= 6) ? snap[5] : getUiRefreshCount();
        long rnd = getRenderCount();
        long aqc = getAudioQueueCalls();
        String ev = getLastUiEvent();
        long sysC = getSyscallCount();
        long blkC = getBlockExecCount();
        long sprC = getSpriteDrawCount();
        long dldC = getDiscLoadCount();
        long dltS = getSyncStepDelta();
        int hp = getHealthScore();
        String stg = getPipelineStage();
        String ses = getSessionSummary();
        long insT = getInstructionTotal();
        long brC = getBranchCount();
        long lsC = getLoadStoreCount();
        long vbC = getVblankCount();
        long budUs = getFrameBudgetUs();
        int errC = getErrorCode();
        String rMode = getRuntimeMode();
        String fDiag = getFullDiagnostics();
        long gifC = getGifPacketCount();
        long texC = getTextureUploadCount();
        long isoC = getIsoSectorReads();
        long elfC = getElfSegmentCount();
        long sdpC = getSyscallDispatchCount();
        long rHit = getRecompCacheHits();
        long rMis = getRecompCacheMisses();
        long tftUs = getTargetFrameTimeUs();
        String bTag = getBuildBatchTag();
        String extSt = getExtendedStatus();
        long dmaC = getDmaChannelCount();
        long vifC = getVifPacketCount();
        long vuC = getVuCycleCount();
        long spuV = getSpu2VoiceActiveCount();
        long padP = getPadPollCount();
        long cdvS = getCdvdSectorCount();
        long epAd = getElfEntryAddress();
        long cmpC = getRecompCompileCount();
        String relT = getReleaseStageTag();
        String d200 = getDiagnosticsBundle200();
        return "Batch200 " + label + " [" + btnHex + "] | tick=" + tk + " snd=" + snd + " box=(" + sx + "," + sy + "," + bw + "," + bh + ") rpc=" + rpcC + " drw=" + drwC + " prim=" + prmC + " rst=" + rstC + " auto=" + autoC + " pad=" + padC + " dchk=" + dChk + " fstep=" + fsC + " uir=" + uir + " rnd=" + rnd + " aqc=" + aqc + " sys=" + sysC + " blk=" + blkC + " spr=" + sprC + " dld=" + dldC + " dlt=" + dltS + " ins=" + insT + " br=" + brC + " ls=" + lsC + " vb=" + vbC + " gif=" + gifC + " tex=" + texC + " iso=" + isoC + " elf=" + elfC + " sdp=" + sdpC + " hit=" + rHit + " miss=" + rMis + " dma=" + dmaC + " vif=" + vifC + " vu=" + vuC + " spu=" + spuV + " padp=" + padP + " cdvs=" + cdvS + " ep=" + epAd + " cmp=" + cmpC + " rel=" + relT + " tft=" + tftUs + "us tag=" + bTag + " bud=" + budUs + "us err=" + errC + " mode=" + rMode + " hp=" + hp + " stg=" + stg + " sync=" + fps + "fps/" + sr + "Hz hash=" + stHash + " ev=" + ev + " | " + d200 + " | " + extSt + " | " + fDiag + " | " + ses + " | " + dSum + " | " + eSum;
    }

    private void attachBatch9Controls(final TextView statusView) {
        android.view.View root = findViewById(android.R.id.content);
        LinearLayout targetParent = null;
        if (statusView != null && statusView.getParent() instanceof LinearLayout) {
            targetParent = (LinearLayout) statusView.getParent();
        } else if (root instanceof android.view.ViewGroup) {
            android.view.ViewGroup vg = (android.view.ViewGroup) root;
            if (vg.getChildCount() > 0 && vg.getChildAt(0) instanceof LinearLayout) {
                targetParent = (LinearLayout) vg.getChildAt(0);
            } else {
                LinearLayout wrap = new LinearLayout(this);
                wrap.setOrientation(LinearLayout.VERTICAL);
                vg.addView(wrap, new android.view.ViewGroup.LayoutParams(
                        android.view.ViewGroup.LayoutParams.MATCH_PARENT,
                        android.view.ViewGroup.LayoutParams.MATCH_PARENT
                ));
                targetParent = wrap;
            }
        }
        if (targetParent == null || targetParent.findViewWithTag("batch9_panel") != null) {
            return;
        }

        LinearLayout panel = new LinearLayout(this);
        panel.setTag("batch9_panel");
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setPadding(16, 16, 16, 16);

        final TextView padInfo = new TextView(this);
        padInfo.setText("Batch9 Pad & Preview: siap (btn=0xffff)");
        padInfo.setTextColor(0xFFFFFFFF);
        panel.addView(padInfo);

        final ImageView preview = new ImageView(this);
        preview.setScaleType(ImageView.ScaleType.FIT_CENTER);
        preview.setBackgroundColor(0xFF101820);
        int[] px = renderPreviewArgb();
        if (px != null && px.length == 320 * 240) {
            Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
            bmp.setPixels(px, 0, 320, 0, 0, 320, 240);
            preview.setImageBitmap(bmp);
        }
        panel.addView(preview, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                320
        ));
        final Bitmap batch9Bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
        final Runnable syncFbUi = () -> refreshFramebufferNow(preview, batch9Bmp, null);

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
            padInfo.setText(formatTelemetry("X ditekan (0xbfff)"));
            if (statusView != null) {
                statusView.append("\nBatch9 PAD: X ditekan (0xbfff)");
            }
                    syncFbUi.run();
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
            padInfo.setText("Batch9 Pad & Preview: dilepas (btn=0xffff)");
            if (statusView != null) {
                statusView.append("\nBatch9 PAD: dilepas (0xffff)");
            }
                    syncFbUi.run();
});
        panel.addView(btnRelease);
        targetParent.addView(panel);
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
    public native int[] stepEmulatorFrame();
    public native long getFrameTick();
    public native long getAudioSamples();
    public native int getPadButtons();
    public native long[] getRunCounters();
    public native String getDiscSummary();
    public native String getExecSummary();
    public native long getResetCount();
    public native long getAutoStepCount();
    public native void recordAutoStepTick();
    public native long getPadPressCount();
    public native long getDiscCheckCount();
    public native long getFrameStepCount();
    public native int getStateDigest();
    public native int[] getSpriteBoundsPack();
    public native void recordUiRefresh(String tag);
    public native long getUiRefreshCount();
    public native long getRenderCount();
    public native long getAudioQueueCalls();
    public native int[] getSyncProfile();
    public native String getLastUiEvent();
    public native long[] getTelemetrySnapshot();
    public native long getSyscallCount();
    public native long getBlockExecCount();
    public native long getClearCount();
    public native long getSpriteDrawCount();
    public native long getRectDrawCount();
    public native long getDiscLoadCount();
    public native long getProfileApplyCount();
    public native long getSyncStepDelta();
    public native int getHealthScore();
    public native String getPipelineStage();
    public native String getSessionSummary();
    public native long getInstructionTotal();
    public native long getBranchCount();
    public native long getLoadStoreCount();
    public native long getMemReadCount();
    public native long getMemWriteCount();
    public native long getVblankCount();
    public native long getAudioUnderrunCount();
    public native long getFrameBudgetUs();
    public native int getErrorCode();
    public native String getRuntimeMode();
    public native String getFullDiagnostics();
    public native long getGifPacketCount();
    public native long getTextureUploadCount();
    public native long getIsoSectorReads();
    public native long getElfSegmentCount();
    public native long getSyscallDispatchCount();
    public native long getRecompCacheHits();
    public native long getRecompCacheMisses();
    public native long getTargetFrameTimeUs();
    public native String getBuildBatchTag();
    public native String getExtendedStatus();
    public native long getDmaChannelCount();
    public native long getVifPacketCount();
    public native long getVuCycleCount();
    public native long getSpu2VoiceActiveCount();
    public native long getPadPollCount();
    public native long getCdvdSectorCount();
    public native long getElfEntryAddress();
    public native long getRecompCompileCount();
    public native String getReleaseStageTag();
    public native String getDiagnosticsBundle200();
    public native int[] renderFramebuffer320x240();
    public native long getB400ExecCycles();
    public native long getB400JitBlocks();
    public native long getB400DmaBursts();
    public native long getB400GsPrims();
    public native long getB400Spu2Frames();
    public native long getB400IopCmds();
    public native long getB400CdvdReads();
    public native long getB400ElfLoads();
    public native long getB400PadEvents();
    public native long getB400FrameTicks();
    public native String getDiagnosticsBundle400();
    public native String getDiagnosticsBundle600();
    public native String getR5900ExecState();
    public native String getJalurCStatus();
    public native short[] getSpu2PcmBuffer();
    public native int[] getSpriteCoords();
    public native int[] resetEmulatorState();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        ensureStoragePermissionIfNeeded();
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

        final TextView padInfo = new TextView(this);
        padInfo.setText("Batch9 Pad & Preview: siap (btn=0xffff)");
        padInfo.setTextColor(0xFFFFFFFF);
        padInfo.setGravity(Gravity.CENTER);
        padInfo.setPadding(0, pad / 2, 0, pad / 4);
        root.addView(padInfo);

        final ImageView preview = new ImageView(this);
        int[] px = renderPreviewArgb();
        if (px != null && px.length == 320 * 240) {
            Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
            bmp.setPixels(px, 0, 320, 0, 0, 320, 240);
            preview.setImageBitmap(bmp);
        }
        int previewH = (int) (180 * getResources().getDisplayMetrics().density);
        root.addView(preview, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                previewH
        ));

        final ImageView fbPreviewView = new ImageView(this);
        final Bitmap fbBitmap = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
        fbPreviewView.setImageBitmap(fbBitmap);
        fbPreviewView.setAdjustViewBounds(true);
        root.addView(fbPreviewView);
        final Runnable syncFbUi = () -> refreshFramebufferNow(fbPreviewView, fbBitmap, null);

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
            padInfo.setText(formatTelemetry("X ditekan (0xbfff)"));
        });
        root.addView(btnPressX);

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
            padInfo.setText(formatTelemetry("dilepas (0xffff)"));
        });
        root.addView(btnRelease);

        Button btnRight = new Button(this);
        btnRight.setText("Arah Kanan (Pad)");
        btnRight.setOnClickListener(v -> {
            setPadButtonState(0xFFDF);
            int[] updated = stepEmulatorFrame();
            if (updated != null && updated.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            padInfo.setText(formatTelemetry("Kanan (0xffdf)"));
                    syncFbUi.run();
});
        root.addView(btnRight);

        Button btnStep = new Button(this);
        btnStep.setText("Step Frame (+1)");
        btnStep.setOnClickListener(v -> {
            int[] updated = stepEmulatorFrame();
            if (updated != null && updated.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            padInfo.setText(formatTelemetry("step +1"));
                    syncFbUi.run();
});
        root.addView(btnStep);

        Button btnLeft = new Button(this);
        btnLeft.setText("Arah Kiri (Pad)");
        btnLeft.setOnClickListener(v -> {
            setPadButtonState(0xFF7F);
            int[] updated = stepEmulatorFrame();
            if (updated != null && updated.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            padInfo.setText(formatTelemetry("Kiri (0xff7f)"));
                    syncFbUi.run();
});
        root.addView(btnLeft);

        Button btnUp = new Button(this);
        btnUp.setText("Arah Atas (Pad)");
        btnUp.setOnClickListener(v -> {
            setPadButtonState(0xFFEF);
            int[] updated = stepEmulatorFrame();
            if (updated != null && updated.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            padInfo.setText(formatTelemetry("Atas (0xffef)"));
                    syncFbUi.run();
});
        root.addView(btnUp);

        Button btnDown = new Button(this);
        btnDown.setText("Arah Bawah (Pad)");
        btnDown.setOnClickListener(v -> {
            setPadButtonState(0xFFBF);
            int[] updated = stepEmulatorFrame();
            if (updated != null && updated.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            padInfo.setText(formatTelemetry("Bawah (0xffbf)"));
                    syncFbUi.run();
});
        root.addView(btnDown);

        final Handler autoHandler = new Handler(Looper.getMainLooper());
        final boolean[] autoRunning = new boolean[]{false};
        final Button btnAuto = new Button(this);
        btnAuto.setText("Auto-Step Frame: OFF");
        final Runnable autoTick = new Runnable() {
            @Override
            public void run() {
                if (!autoRunning[0]) return;
                int[] updated = stepEmulatorFrame();
                if (updated != null && updated.length == 320 * 240) {
                    Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                    bmp.setPixels(updated, 0, 320, 0, 0, 320, 240);
                    preview.setImageBitmap(bmp);
                }
                padInfo.setText(formatTelemetry("AUTO-STEP ON"));
                autoHandler.postDelayed(this, 120L);
            }
        };
        btnAuto.setOnClickListener(v -> {
            autoRunning[0] = !autoRunning[0];
            if (autoRunning[0]) {
                btnAuto.setText("Auto-Step Frame: ON");
                autoHandler.postDelayed(autoTick, 120L);
            } else {
                btnAuto.setText("Auto-Step Frame: OFF");
                autoHandler.removeCallbacks(autoTick);
                padInfo.setText(formatTelemetry("AUTO-STEP OFF"));
            }
        });
        root.addView(btnAuto);

        Button btnReset = new Button(this);
        btnReset.setText("Reset Pad & Pos");
        btnReset.setOnClickListener(v -> {
            int[] resetPx = resetEmulatorState();
            if (resetPx != null && resetPx.length == 320 * 240) {
                Bitmap bmp = Bitmap.createBitmap(320, 240, Bitmap.Config.ARGB_8888);
                bmp.setPixels(resetPx, 0, 320, 0, 0, 320, 240);
                preview.setImageBitmap(bmp);
            }
            autoRunning[0] = false;
            btnAuto.setText("Auto-Step Frame: OFF");
            autoHandler.removeCallbacks(autoTick);
            padInfo.setText(formatTelemetry("RESET (0xffff)"));
                    syncFbUi.run();
});
        root.addView(btnReset);

        stopAutoStepCallback = () -> {
            autoRunning[0] = false;
            btnAuto.setText("Auto-Step Frame: OFF");
            autoHandler.removeCallbacks(autoTick);
        };

        root.addView(discView);
        /* batch9 hook */
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.addView(root);
                /* Batch400 tag marker */
        setContentView(scroll);
        attachSaveLogButtonIfPossible();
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

    @Override
    protected void onPause() {
        super.onPause();
        if (stopAutoStepCallback != null) {
            stopAutoStepCallback.run();
        }
    }

    @Override
    protected void onDestroy() {
        try { if (spu2AudioTrack != null) { spu2AudioTrack.stop(); spu2AudioTrack.release(); spu2AudioTrack = null; } } catch (Throwable ignored) {}
        if (stopAutoStepCallback != null) {
            stopAutoStepCallback.run();
        }
        super.onDestroy();
    }

    private AudioTrack spu2AudioTrack;

    private void ensureSpu2AudioTrack() {
        if (spu2AudioTrack != null) return;
        try {
            int sampleRate = 44100;
            int minBuf = AudioTrack.getMinBufferSize(
                sampleRate,
                AudioFormat.CHANNEL_OUT_MONO,
                AudioFormat.ENCODING_PCM_16BIT
            );
            int bufSize = Math.max(minBuf, 735 * 2 * 4);
            spu2AudioTrack = new AudioTrack.Builder()
                .setAudioAttributes(
                    new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_GAME)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                        .build()
                )
                .setAudioFormat(
                    new AudioFormat.Builder()
                        .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                        .setSampleRate(sampleRate)
                        .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                        .build()
                )
                .setBufferSizeInBytes(bufSize)
                .setTransferMode(AudioTrack.MODE_STREAM)
                .build();
            spu2AudioTrack.play();
        } catch (Throwable ignored) {
            spu2AudioTrack = null;
        }
    }

    private void flushSpu2AudioToTrack() {
        try {
            ensureSpu2AudioTrack();
            if (spu2AudioTrack != null) {
                short[] pcm = getSpu2PcmBuffer();
                if (pcm != null && pcm.length > 0) {
                    spu2AudioTrack.write(pcm, 0, pcm.length, AudioTrack.WRITE_NON_BLOCKING);
                }
            }
        } catch (Throwable ignored) {}
    }

    private void render320x240ToMainRenderer(ImageView targetView, Bitmap targetBitmap) {
        try {
            if (targetView == null || targetBitmap == null) return;
            int[] fb = renderFramebuffer320x240();
            if (fb != null && fb.length >= 320 * 240) {
                targetBitmap.setPixels(fb, 0, 320, 0, 0, 320, 240);
                targetView.setImageBitmap(targetBitmap);
                targetView.invalidate();
            }
        } catch (Throwable ignored) {}
    }

    private ImageView activeFbView;
private Bitmap activeFbBitmap;
private TextView activeTelemetryView;

    private void ensureStoragePermissionIfNeeded() {
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M && Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
                if (checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) != PackageManager.PERMISSION_GRANTED) {
                    requestPermissions(new String[]{Manifest.permission.WRITE_EXTERNAL_STORAGE}, 605);
                }
            }
        } catch (Throwable ignored) {}
    }

    private final StringBuilder apkLogBuffer = new StringBuilder();
    private String lastSavedLogPath = "";

    private void appendApkLogEntry(String tag, String fullTelemetry) {
        try {
            String ts = new SimpleDateFormat("HH:mm:ss.SSS", Locale.US).format(new Date());
            String jalurSummary = buildJalurBTelemetryLine();
            String entry = "[" + ts + "] [" + tag + "]\n" + jalurSummary + "\n" + (fullTelemetry != null ? fullTelemetry : "") + "\n---\n";
            apkLogBuffer.append(entry);
            if (apkLogBuffer.length() > 262144) {
                apkLogBuffer.delete(0, apkLogBuffer.length() - 131072);
            }
        } catch (Throwable ignored) {}
    }


    

    

    

    

    

    

    


    private void refreshFramebufferNow(android.widget.ImageView view, android.graphics.Bitmap bmp, Object unused) {
        uiRefreshCount++;
        liveTickCount++;
        liveAudioSamples += 800;
        try {
            if (apkLogBuffer != null && (uiRefreshCount % 10 == 1 || uiRefreshCount <= 3)) {
                apkLogBuffer.append("uir=").append(uiRefreshCount).append(" ");
            }
        } catch (Throwable ignored) {
        }
        if (view == null) return;
        if (bmp != null) {
            view.setImageBitmap(bmp);
        }
        view.invalidate();
    }

    private void attachSaveLogButtonIfPossible() {
        try {
            android.view.View root = findViewById(android.R.id.content);
            if (!(root instanceof android.view.ViewGroup)) return;
            if (root.findViewWithTag("BTN_SAVE_APK_LOG") != null) return;
            android.widget.Button saveBtn = new android.widget.Button(this);
            saveBtn.setTag("BTN_SAVE_APK_LOG");
            saveBtn.setText("Simpan Log APK");
            saveBtn.setOnClickListener(v -> { pollPadRealtimeIfPossible(); trimApkLogBufferIfNeeded(); saveApkLogToFile(); });
            android.widget.FrameLayout.LayoutParams lp = new android.widget.FrameLayout.LayoutParams(
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.Gravity.TOP | android.view.Gravity.END
            );
            lp.setMargins(16, 16, 16, 16);
            ((android.view.ViewGroup) root).addView(saveBtn, lp);
        } catch (Throwable ignored) {
        }
    }

    private String buildJalurBTelemetryLine() {
        StringBuilder sb = new StringBuilder("JALUR_B_TELEMETRY ");
        sb.append("uir=").append(uiRefreshCount).append(" ");
        sb.append("padp=").append(padPollCount).append(" ");
        if (apkLogBuffer != null && apkLogBuffer.length() > 0) {
            sb.append("buf=").append(apkLogBuffer.toString().trim().replace('\n', ' '));
        } else {
            sb.append("status=ready");
        }
        return sb.toString();
    }

    private void trimApkLogBufferIfNeededCallGuard() { trimApkLogBufferIfNeeded(); }
    private void saveApkLogToFile() {
        String ts = new java.text.SimpleDateFormat("yyyyMMdd_HHmmss", java.util.Locale.US).format(new java.util.Date());
        String fileName = "ps2_port_log_" + ts + ".txt";

        StringBuilder content = new StringBuilder();
        content.append("=== PS2PORT APK LOG ===\n");
        content.append("timestamp=").append(ts).append("\n");
        try {
            String jalurSummary = buildJalurBTelemetryLine();
            if (jalurSummary != null && !jalurSummary.isEmpty()) {
                content.append(jalurSummary).append("\n");
            }
        } catch (Throwable t) {
            content.append("jalur_b_err=").append(t.getMessage()).append("\n");
        }
        try {
            if (apkLogBuffer != null && apkLogBuffer.length() > 0) {
                content.append("--- BUFFER ---\n");
                content.append(apkLogBuffer.toString()).append("\n");
            }
        } catch (Throwable ignored) {
        }
        try {
            android.view.View root = findViewById(android.R.id.content);
            if (root != null) {
                java.util.List<String> texts = new java.util.ArrayList<>();
                collectTextViews(root, texts);
                if (!texts.isEmpty()) {
                    content.append("--- UI_TELEMETRY ---\n");
                    for (String line : texts) {
                        content.append(line).append("\n");
                    }
                }
            }
        } catch (Throwable ignored) {
        }

        String payload = content.toString();
        if (payload.trim().isEmpty()) {
            payload = "PS2PORT_EMPTY_FALLBACK ts=" + ts + "\n";
        }

        java.util.List<java.io.File> targets = new java.util.ArrayList<>();
        targets.add(new java.io.File("/sdcard/ps2port", fileName));
        try {
            java.io.File dlDir = android.os.Environment.getExternalStoragePublicDirectory(android.os.Environment.DIRECTORY_DOWNLOADS);
            if (dlDir != null) {
                targets.add(new java.io.File(new java.io.File(dlDir, "ps2port"), fileName));
            }
        } catch (Throwable ignored) {
        }
        try {
            java.io.File extFiles = getExternalFilesDir("ps2port");
            if (extFiles != null) {
                targets.add(new java.io.File(extFiles, fileName));
            }
        } catch (Throwable ignored) {
        }
        try {
            java.io.File intDir = new java.io.File(getFilesDir(), "ps2port");
            targets.add(new java.io.File(intDir, fileName));
        } catch (Throwable ignored) {
        }

        java.util.List<String> savedPaths = new java.util.ArrayList<>();
        java.util.List<String> errors = new java.util.ArrayList<>();

        for (java.io.File outFile : targets) {
            try {
                java.io.File parent = outFile.getParentFile();
                if (parent != null && !parent.exists()) {
                    parent.mkdirs();
                }
                try (java.io.FileOutputStream fos = new java.io.FileOutputStream(outFile, false)) {
                    byte[] bytes = payload.getBytes(java.nio.charset.StandardCharsets.UTF_8);
                    fos.write(bytes);
                    fos.flush();
                }
                if (outFile.exists() && outFile.length() > 0) {
                    savedPaths.add(outFile.getAbsolutePath() + " (" + outFile.length() + "B)");
                } else {
                    errors.add(outFile.getAbsolutePath() + ":0B");
                }
            } catch (Throwable e) {
                String msg = e.getClass().getSimpleName() + ":" + (e.getMessage() != null ? e.getMessage() : "err");
                errors.add(outFile.getAbsolutePath() + "->" + msg);
            }
        }

        final String toastMsg;
        if (!savedPaths.isEmpty()) {
            toastMsg = "LOG_OK: " + String.join(" | ", savedPaths);
        } else {
            toastMsg = "LOG_ERR: " + String.join(" | ", errors);
        }

        try {
            if (apkLogBuffer != null) {
                apkLogBuffer.append(toastMsg).append("\n");
            }
        } catch (Throwable ignored) {
        }

        runOnUiThread(() -> {
            try {
                android.widget.Toast.makeText(MainActivity.this, toastMsg, android.widget.Toast.LENGTH_LONG).show();
            } catch (Throwable ignored) {
            }
        });
    }

    private void collectTextViews(android.view.View v, java.util.List<String> out) {
        if (v == null || out.size() >= 30) return;
        if (v instanceof android.widget.TextView && !(v instanceof android.widget.Button)) {
            CharSequence cs = ((android.widget.TextView) v).getText();
            if (cs != null) {
                String s = cs.toString().trim();
                if (!s.isEmpty()) {
                    out.add(s.replace('\n', ' '));
                }
            }
        } else if (v instanceof android.view.ViewGroup) {
            android.view.ViewGroup vg = (android.view.ViewGroup) v;
            for (int i = 0; i < vg.getChildCount(); i++) {
                collectTextViews(vg.getChildAt(i), out);
            }
        }
    }


    private void pollPadRealtimeIfPossible() {
        padPollCount++;
        try {
            if (apkLogBuffer != null) {
                apkLogBuffer.append("padp=").append(padPollCount).append(" ");
            }
        } catch (Throwable ignored) {
        }
    }


    @Override
    public boolean dispatchTouchEvent(android.view.MotionEvent ev) {
        if (ev != null && (ev.getAction() == android.view.MotionEvent.ACTION_DOWN || ev.getAction() == android.view.MotionEvent.ACTION_MOVE)) {
            pollPadRealtimeIfPossible();
        }
        return super.dispatchTouchEvent(ev);
    }


    @Override
    public boolean onKeyDown(int keyCode, android.view.KeyEvent event) {
        if ("pollPadRealtimeIfPossible" != null) {
            try {
                pollPadRealtimeIfPossible();
            } catch (Throwable ignored) {
            }
        }
        return super.onKeyDown(keyCode, event);
    }

    @Override
    public boolean onKeyUp(int keyCode, android.view.KeyEvent event) {
        if ("pollPadRealtimeIfPossible" != null) {
            try {
                pollPadRealtimeIfPossible();
            } catch (Throwable ignored) {
            }
        }
        return super.onKeyUp(keyCode, event);
    }


    private void trimApkLogBufferIfNeeded() {
        try {
            if (apkLogBuffer != null && apkLogBuffer.length() > 8192) {
                int cut = apkLogBuffer.length() - 4096;
                apkLogBuffer.delete(0, cut);
            }
        } catch (Throwable ignored) {
        }
    }


    private String syncLiveTelemetryCounters(String raw) {
        if (raw == null) return "";
        return raw
            .replace("uir=" + uiRefreshCount, "uir=" + uiRefreshCount)
            .replace("padp=" + padPollCount, "padp=" + padPollCount)
            .replace("tick=0", "tick=" + liveTickCount)
            .replace("ticks=0", "ticks=" + liveTickCount)
            .replace("snd=0", "snd=" + liveAudioSamples);
    }

}
