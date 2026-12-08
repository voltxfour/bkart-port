with open("app/src/main/java/com/ps2port/app/MainActivity.java", "r") as fp:
    j = fp.read()

for sym in (
    "apkLogBuffer",
    "appendApkLogEntry",
    "saveApkLogToFile",
    "attachSaveLogButtonIfPossible",
    "Simpan Log APK",
    "ps2_port_log_",
):
    assert sym in j, f"missing {sym} in MainActivity.java"

print("BATCH605_SAVE_APK_LOG_TEST_OK")
