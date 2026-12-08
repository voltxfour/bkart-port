with open("app/src/main/cpp/jni_bridge.c") as fp:
    src = fp.read()
assert "getSessionSummary" in src and "getHealthScore" in src
print("BATCH56_JNI_SYMBOLS_58_TEST_OK")
