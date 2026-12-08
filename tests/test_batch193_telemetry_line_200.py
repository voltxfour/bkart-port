with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch200" in src and "getDiagnosticsBundle200" in src
print("BATCH193_TELEMETRY_LINE_200_TEST_OK")
