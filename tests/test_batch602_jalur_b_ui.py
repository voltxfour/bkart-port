with open("app/src/main/java/com/ps2port/app/MainActivity.java", "r") as fp:
    j = fp.read()

assert "getDiagnosticsBundle600()" in j, "missing getDiagnosticsBundle600 call/decl in MainActivity.java"
assert "getR5900ExecState()" in j, "missing getR5900ExecState call/decl in MainActivity.java"
assert "buildJalurBTelemetryLine()" in j, "missing buildJalurBTelemetryLine in MainActivity.java"
print("BATCH602_JALUR_B_UI_TEST_OK")
