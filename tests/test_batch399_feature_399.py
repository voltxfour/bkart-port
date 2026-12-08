with open("app/src/main/cpp/jni_bridge.c") as fp:
    c_src = fp.read()
assert "g_b400_" in c_src
print("BATCH399_FEATURE_399_TEST_OK")
