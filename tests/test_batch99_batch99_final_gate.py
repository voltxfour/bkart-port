with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch150" in src and "getFullDiagnostics" in src
print("BATCH99_FINAL_GATE_TEST_OK")
