with open("app/src/main/cpp/jni_bridge.c") as fp:
    c_src = fp.read()
assert "g_b400_" in c_src
print("BATCH284_FEATURE_284_TEST_OK")
