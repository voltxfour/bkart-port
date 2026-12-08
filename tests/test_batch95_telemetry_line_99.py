with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch200" in src and "getFullDiagnostics" in src
print("BATCH95_TELEMETRY_LINE_99_TEST_OK")
