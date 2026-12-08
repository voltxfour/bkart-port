with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch200" in src and "getDiagnosticsBundle200" in src
print("BATCH200_FINAL_GATE_TEST_OK")
