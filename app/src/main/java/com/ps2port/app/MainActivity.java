package com.ps2port.app;
import android.app.Activity; import android.os.Bundle;
import android.view.Gravity; import android.widget.TextView;
public class MainActivity extends Activity {
  @Override protected void onCreate(Bundle b) {
    super.onCreate(b);
    TextView t = new TextView(this); t.setGravity(Gravity.CENTER);
    t.setText("PS2 Port v0.2\nBoot ELF: SLES_513.02 (Bomberman)\nentry=0x00100008 MIPS\nTahap 1 berjalan");
    setContentView(t);
  }
}
