with open("app/src/main/java/com/ps2port/app/MainActivity.java") as fp:
    src = fp.read()
assert "Batch150" in src and "getSessionSummary" in src
print("BATCH57_JAVA_BINDINGS_58_TEST_OK")
