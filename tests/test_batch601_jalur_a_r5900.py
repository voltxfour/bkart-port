with open("app/src/main/cpp/jni_bridge.c", "r") as fp:
    c_src = fp.read()

for sym in (
    "r5900_fetch_word",
    "r5900_seed_entry_pc",
    "r5900_exec_step_budget",
    "r5900_exec_step_budget(64u);",
    "r5900_seed_entry_pc(0x00100008u);",
    "Java_com_ps2port_app_MainActivity_getR5900ExecState",
):
    assert sym in c_src, f"missing {sym}"

print("BATCH601_JALUR_A_R5900_TEST_OK")
