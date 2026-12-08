with open("app/src/main/java/com/ps2port/app/MainActivity.java") as f:
    j = f.read()
for sym in ["getSpriteBoundsPack", "getUiRefreshCount", "getRenderCount", "getAudioQueueCalls", "getSyncProfile", "getLastUiEvent", "getTelemetrySnapshot", "Batch200"]:
    assert sym in j, sym
print("BATCH36_JAVA_BINDINGS_TEST_OK")
