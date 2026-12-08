with open("app/src/main/cpp/jni_bridge.c") as fp:
    src = fp.read()
for sym in ["getDmaChannelCount", "getVifPacketCount", "getVuCycleCount", "getCdvdSectorCount", "getDiagnosticsBundle200"]:
    assert sym in src, sym
print("BATCH191_JNI_SYMBOLS_200_TEST_OK")
