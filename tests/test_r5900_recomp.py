import hashlib
import importlib.util
import os
import struct
import tempfile

spec = importlib.util.spec_from_file_location("r5900_recomp", os.path.join(os.path.dirname(__file__), "..", "tools", "r5900_recomp.py"))
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
emit_c_range = mod.emit_c_range

buf = bytearray(b"".join(struct.pack("<I", w) for w in [0x00000000, 0x3C020027, 0x24427500, 0x0000000C]))
with tempfile.NamedTemporaryFile(delete=False) as tf:
    tf.write(buf)
    tmp_path = tf.name

try:
    md5_before = hashlib.md5(open(tmp_path, "rb").read()).hexdigest()
    orig_c = emit_c_range(tmp_path, 0x1000, 0x1010, base_off=0, base_vaddr=0x1000)
    assert "void recompiled_0x00001000" in orig_c
    assert "st->gpr[2] = (uint64_t)((int32_t)(0x0027u << 16));" in orig_c

    with open(tmp_path, "r+b") as f:
        f.seek(4)
        f.write(struct.pack("<I", 0x3C030010))
    mut_c = emit_c_range(tmp_path, 0x1000, 0x1010, base_off=0, base_vaddr=0x1000)
    assert mut_c != orig_c, "Mutasi instruksi harus mengubah hasil recompile C"
    assert "st->gpr[3] = (uint64_t)((int32_t)(0x0010u << 16));" in mut_c

    with open(tmp_path, "r+b") as f:
        f.seek(4)
        f.write(buf[4:8])
    md5_after = hashlib.md5(open(tmp_path, "rb").read()).hexdigest()
    assert md5_before == md5_after, "MD5 setelah pulih harus sama"
    print(f"RECOMP_MUTATION_TEST_OK md5={md5_after}")
finally:
    if os.path.exists(tmp_path):
        os.remove(tmp_path)
