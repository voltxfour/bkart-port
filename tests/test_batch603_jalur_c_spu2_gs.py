with open("app/src/main/cpp/jni_bridge.c", "r") as fp:
    c = fp.read()

for sym in (
    "spu2_synth_step",
    "gs_pipeline_present_step",
    "Java_com_ps2port_app_MainActivity_getJalurCStatus",
    "spu2_synth_step(735u);",
    "gs_pipeline_present_step(8u);",
):
    assert sym in c, f"missing {sym}"

print("BATCH603_JALUR_C_SPU2_GS_TEST_OK")
