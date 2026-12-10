package com.ps2port.app;

import android.app.Activity;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;

public class MainActivity extends Activity {
    private int surfaceW = 1280;
    private int surfaceH = 720;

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

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);

        Button openSettingsBtn = new Button(this);
        openSettingsBtn.setText("PENGATURAN");
        openSettingsBtn.setOnClickListener(v ->
            GraphicsSettings.createDialog(this, new GraphicsSettings.OnChangedListener() {
                @Override
                public void onSettingsChanged(GraphicsSettings updated) {
                    int[] res = updated.computeRenderResolution(surfaceW, surfaceH);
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
                }
            }).show()
        );

        root.addView(openSettingsBtn);
        setContentView(root);
    }
}
