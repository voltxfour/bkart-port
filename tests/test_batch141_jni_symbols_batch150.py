with open("app/src/main/cpp/jni_bridge.c") as fp:
    src = fp.read()
for sym in ["getGifPacketCount", "getTextureUploadCount", "getIsoSectorReads", "getElfSegmentCount", "getExtendedStatus"]:
    assert sym in src, sym
print("BATCH141_JNI_SYMBOLS_BATCH150_TEST_OK")
