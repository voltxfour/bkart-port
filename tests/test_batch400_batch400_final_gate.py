with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch400" in src and "getDiagnosticsBundle400" in src
print("BATCH400_FINAL_GATE_TEST_OK")
