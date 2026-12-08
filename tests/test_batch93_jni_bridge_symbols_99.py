with open("app/src/main/cpp/jni_bridge.c") as fp:
    src = fp.read()
for sym in ["getInstructionTotal", "getBranchCount", "getLoadStoreCount", "getVblankCount", "getFullDiagnostics"]:
    assert sym in src, sym
print("BATCH93_JNI_BRIDGE_SYMBOLS_99_TEST_OK")
