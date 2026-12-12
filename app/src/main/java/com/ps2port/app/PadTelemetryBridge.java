package com.ps2port.app;

public final class PadTelemetryBridge {
    private int uiRefreshCount = 0;
    private int padPollCount = 0;
    private int liveTickCount = 0;
    private int liveAudioSamples = 0;

    public synchronized int onFrameTick(int audioFramesPerTick) {
        uiRefreshCount++;
        liveTickCount++;
        liveAudioSamples += Math.max(0, audioFramesPerTick);
        return uiRefreshCount;
    }

    public synchronized int onPadPoll() {
        padPollCount++;
        return padPollCount;
    }

    public synchronized int getUiRefreshCount() {
        return uiRefreshCount;
    }

    public synchronized int getPadPollCount() {
        return padPollCount;
    }

    public synchronized int getLiveTickCount() {
        return liveTickCount;
    }

    public synchronized int getLiveAudioSamples() {
        return liveAudioSamples;
    }

    public synchronized void syncExternalAudioSamples(int flushedSamples) {
        if (flushedSamples > liveAudioSamples) {
            liveAudioSamples = flushedSamples;
        }
    }

    public synchronized String formatTelemetryPrefix() {
        return "uir=" + uiRefreshCount
            + " padp=" + padPollCount
            + " tick=" + liveTickCount
            + " snd=" + liveAudioSamples;
    }
}
