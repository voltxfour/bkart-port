with open("app/src/main/cpp/jni_bridge.c", "r") as fp:
    c = fp.read()
assert "Java_com_ps2port_app_MainActivity_getSpu2PcmBuffer" in c

with open("app/src/main/java/com/ps2port/app/MainActivity.java", "r") as fp:
    j = fp.read()
for sym in (
    "AudioTrack",
    "ensureSpu2AudioTrack",
    "flushSpu2AudioToTrack",
    "getSpu2PcmBuffer",
    "render320x240ToMainRenderer",
    "getJalurCStatus",
):
    assert sym in j, f"missing {sym} in MainActivity.java"

print("BATCH604_AUDIOTRACK_FB_MAIN_TEST_OK")
