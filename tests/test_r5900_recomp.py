import hashlib
import importlib.util
import os
import struct
import tempfile

spec = importlib.util.spec_from_file_location("r5900_recomp", os.path.join(os.path.dirname(__file__), "..", "tools", "r5900_recomp.py"))
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
emit_c_range = mod.emit_c_range

buf = bytearray(b"".join(struct.pack("<I", w) for w in [0x8C430004, 0xAC430008, 0xDC440010, 0xFC440018]))
with tempfile.NamedTemporaryFile(delete=False) as tf:
    tf.write(buf)
    tmp_path = tf.name

try:
    md5_before = hashlib.md5(open(tmp_path, "rb").read()).hexdigest()
    orig_c = emit_c_range(tmp_path, 0x1000, 0x1010, base_off=0, base_vaddr=0x1000)
    assert "ee_buf_read32(ram, (uint32_t)(st->gpr[2] + (4)))" in orig_c
    assert "ee_buf_write32(ram, (uint32_t)(st->gpr[2] + (8)), (uint32_t)st->gpr[3]);" in orig_c
    assert "ee_buf_read64(ram, (uint32_t)(st->gpr[2] + (16)))" in orig_c
    assert "ee_buf_write64(ram, (uint32_t)(st->gpr[2] + (24)), st->gpr[4]);" in orig_c

    with open(tmp_path, "r+b") as f:
        f.seek(0)
        f.write(struct.pack("<I", 0x8C45000C))
    mut_c = emit_c_range(tmp_path, 0x1000, 0x1010, base_off=0, base_vaddr=0x1000)
    assert mut_c != orig_c
    assert "st->gpr[5] = (uint64_t)(int64_t)(int32_t)ee_buf_read32(ram, (uint32_t)(st->gpr[2] + (12)));" in mut_c

    with open(tmp_path, "r+b") as f:
        f.seek(0)
        f.write(buf[0:4])
    md5_after = hashlib.md5(open(tmp_path, "rb").read()).hexdigest()
    assert md5_before == md5_after
    print(f"RECOMP_LOADSTORE_TEST_OK md5={md5_after}")
finally:
    if os.path.exists(tmp_path):
        os.remove(tmp_path)
