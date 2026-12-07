package com.ps2port.app;

import android.app.Activity;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.TextView;

public class MainActivity extends Activity {
  private static boolean nativeLoaded = false;

  static {
    try {
      System.loadLibrary("ps2_r5900");
      nativeLoaded = true;
    } catch (Throwable t) {
      nativeLoaded = false;
    }
  }

  public native String runNativeSmoke();

  @Override
  protected void onCreate(Bundle b) {
    super.onCreate(b);
    TextView t = new TextView(this);
    t.setGravity(Gravity.CENTER);
    t.setPadding(32, 32, 32, 32);

    String msg;
    if (nativeLoaded) {
      try {
        msg = runNativeSmoke();
      } catch (Throwable ex) {
        msg = "PS2 Port v0.2\nBoot ELF: SLES_513.02 (Bomberman)\nentry=0x00100008 MIPS\nNative error: " + ex.getMessage();
      }
    } else {
      msg = "PS2 Port v0.2\nBoot ELF: SLES_513.02 (Bomberman)\nentry=0x00100008 MIPS\nTahap 1 berjalan (libps2_r5900 belum termuat)";
    }

    t.setText(msg);
    setContentView(t);
  }
}
