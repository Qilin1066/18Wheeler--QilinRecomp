#!/usr/bin/env python3
"""Checks of difftest.py that need neither QEMU nor the game (CTest: difftest_test).

- Its addresses are the known build's (wheeler/recomp/known_builds.cpp): the program's SHA-256
  and the start-up's copy, which both machines must hold where the game runs it.
- It finds the functions to try in other floating-point modes from table.cpp, and doesn't take
  a mode stop for a read of FPSCR.
- It reads the harness's results through a thread (Windows' select() takes only sockets): whole
  results, a time-out when the harness says nothing, the end when it stops.
"""
import os
import re
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import difftest  # noqa: E402

failures = []


def check(ok, what):
    if not ok:
        failures.append(what)
        print(f"FAIL: {what}")


def known_build():
    with open(os.path.join(ROOT, "wheeler", "recomp", "known_builds.cpp"), encoding="utf-8") as f:
        text = f.read()
    sha = re.search(r'\.sha256 = "([0-9a-f]{64})",\s*\.file = "1ST_READ.BIN"', text)
    copy = re.search(r"\.startup_copy = \{\.source = 0x([0-9A-Fa-f]+)u, \.destination = 0x([0-9A-Fa-f]+)u, "
                     r"\.end = 0x([0-9A-Fa-f]+)u\}", text)
    return sha[1], tuple(int(x, 16) for x in copy.groups())


def test_constants():
    sha, (source, destination, end) = known_build()
    check(difftest.PROGRAM_SHA256 == sha, "PROGRAM_SHA256 is the known build's")
    check((difftest.COPY_SOURCE, difftest.COPY, difftest.COPY_END) == (source, destination, end),
          "the start-up copy is the known build's")
    check(difftest.BASE < difftest.CODE_END <= difftest.CODE_TOP, "CODE_END inside the image")
    check(difftest.is_code(0x8C0040D4) and difftest.is_code(0x8C020000) and not difftest.is_code(0x8C008000),
          "is_code: the copy and the program, not the gap between")
    check(difftest.alias(0x8C0040D4, 0xAC0040D4), "a return address in the copy's uncached alias is the same")
    check(not difftest.repairable(0x8C004100) and not difftest.repairable(0x8C100000) and difftest.repairable(0x8CE00000),
          "input repair leaves both code ranges alone")
    for fixed in (difftest.MAGIC, difftest.STUB, difftest.STUB + len(difftest.STUB_CODE) - 1):
        check(not difftest.is_code(fixed), f"{fixed:08x}, the test's own code, is outside the game's")


def test_generated_text():
    with tempfile.TemporaryDirectory() as gen:
        with open(os.path.join(gen, "table.cpp"), "w") as f:
            f.write("    {0x8c004260u, gen::fn_8c004260, true, false},\n"
                    "    {0x8c004350u, gen::fn_8c004350, false, false},\n"
                    "    {0x8c004434u, gen::fn_8c004434, true, true},\n")
        with open(os.path.join(gen, "lifted_000.cpp"), "w") as f:
            f.write("void fn_8c020000(rt::Context& c) {\n    rt::fp_mode_stop(0x8c020002u, c.fpscr);\n}\n"
                    "void fn_8c020100(rt::Context& c) {\n    r0 = c.fpscr;\n}\n"
                    "void fn_8c020200(rt::Context& c) {\n    fn_8c020100(c);\n}\n")
        check(difftest.any_mode_functions(gen) == {0x8C004260, 0x8C004434}, "any-mode functions from table.cpp")
        check(difftest.fpscr_readers(gen) == {0x8C020100, 0x8C020200}, "a mode stop isn't a read of FPSCR")


def test_harness_pipe():
    script = os.path.join(tempfile.mkdtemp(), "fake_harness.py")
    with open(script, "w") as f:
        f.write("import os, sys, time\n"
                "sys.stdin.buffer.read(1)\n"
                "os.write(1, bytes(range(20)))\n"
                "sys.stdin.buffer.read(1)\n"
                "time.sleep(0.6)\n")
    # Lifted runs [harness, image, code end]: here Python, the script and an argument it ignores.
    lifted = difftest.Lifted(sys.executable, script, difftest.CODE_END)
    try:
        lifted.proc.stdin.write(b"x")
        lifted.deadline = time.time() + 5
        check(lifted.read(12) == bytes(range(12)) and lifted.read(8) == bytes(range(12, 20)), "results read whole, in order")
        lifted.deadline = time.time() + 0.2
        try:
            lifted.read(4)
            check(False, "a harness that says nothing times out")
        except TimeoutError:
            pass
        lifted.proc.stdin.write(b"x")
        lifted.deadline = time.time() + 10
        try:
            lifted.read(4)
            check(False, "a harness that ends is its output's end")
        except EOFError:
            pass
    finally:
        lifted.proc.kill()
        lifted.proc.wait()


test_constants()
test_generated_text()
test_harness_pipe()
print("difftest_test: " + (f"{len(failures)} failed" if failures else "all passed"))
sys.exit(1 if failures else 0)
