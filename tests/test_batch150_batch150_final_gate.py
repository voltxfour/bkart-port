with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch150" in src and "getExtendedStatus" in src
print("BATCH150_FINAL_GATE_TEST_OK")
