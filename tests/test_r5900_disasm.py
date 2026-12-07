import hashlib
import importlib.util
import os
import struct
import tempfile

spec = importlib.util.spec_from_file_location("r5900_disasm", os.path.join(os.path.dirname(__file__), "..", "tools", "r5900_disasm.py"))
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
decode_word = mod.decode_word
disasm_range = mod.disasm_range

assert decode_word(0x00100000, 0x00000000) == "nop"
assert decode_word(0x0010011c, 0x3C020027) == "lui v0, 0x0027"
assert decode_word(0x00100124, 0x24427500) == "addiu v0, v0, 29952"
assert decode_word(0x00100000, 0x00431020) == "add v0, v0, v1"

buf = bytearray(b"".join(struct.pack("<I", w) for w in [0x00000000, 0x3C020027, 0x24427500, 0x0000000C]))
with tempfile.NamedTemporaryFile(delete=False) as tf:
    tf.write(buf)
    tmp_path = tf.name

try:
    md5_before = hashlib.md5(open(tmp_path, "rb").read()).hexdigest()
    orig_lines = disasm_range(tmp_path, 0x1000, 0x1010, base_off=0, base_vaddr=0x1000)

    with open(tmp_path, "r+b") as f:
        f.seek(0)
        f.write(struct.pack("<I", 0x0C040100))
    mut_lines = disasm_range(tmp_path, 0x1000, 0x1010, base_off=0, base_vaddr=0x1000)
    assert mut_lines != orig_lines, "Mutasi harus mengubah hasil disasm"

    with open(tmp_path, "r+b") as f:
        f.seek(0)
        f.write(buf[:4])
    md5_after = hashlib.md5(open(tmp_path, "rb").read()).hexdigest()
    assert md5_before == md5_after, "MD5 setelah pulih harus sama"
    print(f"MUTATION_TEST_OK md5={md5_after}")
finally:
    if os.path.exists(tmp_path):
        os.remove(tmp_path)
