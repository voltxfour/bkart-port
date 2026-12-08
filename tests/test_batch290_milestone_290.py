with open("app/src/main/cpp/jni_bridge.c") as fp:
    c_src = fp.read()
with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    j_src = fp.read()
assert "getDiagnosticsBundle400" in c_src and "getDiagnosticsBundle400" in j_src
print("BATCH290_MILESTONE_290_TEST_OK")
