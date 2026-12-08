import os
with open("app/src/main/cpp/jni_bridge.c") as f:
    c = f.read()
for sym in ["getSpriteBoundsPack", "getUiRefreshCount", "getRenderCount", "getAudioQueueCalls", "getSyncProfile", "getLastUiEvent", "getTelemetrySnapshot"]:
    assert sym in c, sym
print("BATCH35_JNI_EXPORTS_TEST_OK")
