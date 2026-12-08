with open("app/src/main/cpp/jni_bridge.c") as fp:
    c_src = fp.read()

for fn in ("b400_reset_counters", "b400_record_step", "b400_record_pad", "b400_record_disc", "b400_record_render"):
    assert fn in c_src, f"missing {fn}"

assert "b400_record_step();" in c_src
assert "b400_record_pad();" in c_src
assert "b400_reset_counters();" in c_src
assert "b400_record_disc(1);" in c_src
assert "b400_record_render();" in c_src
print("BATCH401_B400_HOOKS_TEST_OK")
