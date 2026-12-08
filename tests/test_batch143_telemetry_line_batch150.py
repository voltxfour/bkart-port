with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch200" in src and "getExtendedStatus" in src
print("BATCH143_TELEMETRY_LINE_BATCH150_TEST_OK")
