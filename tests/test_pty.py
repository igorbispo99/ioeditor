#!/usr/bin/env python3
"""End-to-end PTY integration tests for ioeditor (stdlib only)."""

import fcntl
import os
import pty
import re
import select
import shutil
import signal
import struct
import subprocess
import tempfile
import termios
import time

BIN = "./bin/main.out"
ANSI_ESCAPE_RE = re.compile(r"\x1b\[[0-9;?]*[ -/]*[@-~]|\x1b[=>]|\x1b\([A-Z0-9]")


def strip_ansi(data: str) -> str:
    return ANSI_ESCAPE_RE.sub("", data)


def run_pty_session(target_file: str, home_dir: str, actions, rows=26, cols=96):
    pid, fd = pty.fork()
    if pid == 0:
        os.environ["TERM"] = "xterm-256color"
        os.environ["HOME"] = home_dir
        os.execvp(BIN, [BIN, target_file])

    fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack("HHHH", rows, cols, 0, 0))
    chunks = []

    def drain(timeout=0.2):
        end = time.time() + timeout
        while time.time() < end:
            r, _, _ = select.select([fd], [], [], 0.05)
            if fd in r:
                try:
                    data = os.read(fd, 65536)
                except OSError:
                    break
                if not data:
                    break
                chunks.append(data.decode("utf-8", errors="replace"))

    drain(0.35)
    for seq, wait_s in actions:
        os.write(fd, seq)
        time.sleep(wait_s)
        drain(0.1)

    drain(0.25)

    try:
        os.close(fd)
    except OSError:
        pass

    exit_code = None
    for _ in range(20):
        wpid, status = os.waitpid(pid, os.WNOHANG)
        if wpid != 0:
            exit_code = os.waitstatus_to_exitcode(status)
            break
        time.sleep(0.05)
    if exit_code is None:
        os.kill(pid, signal.SIGKILL)
        os.waitpid(pid, 0)
        raise AssertionError("ioeditor process did not exit cleanly")

    return exit_code, "".join(chunks)


def test_cli_usage():
    res = subprocess.run([BIN], capture_output=True, text=True, check=False)
    assert res.returncode != 0, "Expected non-zero exit when called without filename"
    assert "Usage" in res.stdout


def test_open_and_eof_bof_navigation(home_dir: str):
    code, raw = run_pty_session(
        "src/main.c",
        home_dir,
        [
            (b"\x1c", 0.15),  # Ctrl+\ (END_FILE)
            (b"\x1d", 0.15),  # Ctrl+] (BEGIN_FILE)
            (b"\x11n", 0.15), # Ctrl+Q then 'n'
        ],
    )
    assert code == 0, f"Expected exit code 0, got {code}"
    plain = strip_ansi(raw)
    assert "Igor's Own Editor" in plain
    assert "src/main.c | 1/" in plain
    assert "Salvar o buffer modificado?" in plain


def test_edit_enter_and_save(tmp_dir: str, home_dir: str):
    target = os.path.join(tmp_dir, "edit.c")
    with open(target, "w") as f:
        f.write("alpha\nomega\n")

    code, _ = run_pty_session(
        target,
        home_dir,
        [
            (b"int x = 1;", 0.05),
            (b"\n", 0.05),
            (b"\x11", 0.15),  # Ctrl+Q
            (b"s", 0.1),     # Save
            (b"\n", 0.15),   # Confirm filename
        ],
    )
    assert code == 0
    with open(target, "r") as f:
        content = f.read()
    assert content == "int x = 1;\nalpha\nomega\n", f"Unexpected content: {content!r}"


def test_select_and_paste_at_last_line(tmp_dir: str, home_dir: str):
    target = os.path.join(tmp_dir, "paste.txt")
    with open(target, "w") as f:
        f.write("first\nsecond\nthird\n")

    code, _ = run_pty_session(
        target,
        home_dir,
        [
            (b"\x15", 0.1),    # Ctrl+U enter select mode on line 1 ("first")
            (b"\x15", 0.1),    # Ctrl+U finish selection (1 line)
            (b"\x1c", 0.1),    # Ctrl+\ jump to last line ("third")
            (b"\x19", 0.1),    # Ctrl+Y paste at last line
            (b"\x11s\n", 0.2), # Save and exit
        ],
    )
    assert code == 0
    with open(target, "r") as f:
        content = f.read()
    assert content == "first\nsecond\nthird\nfirst\n", f"Unexpected paste content: {content!r}"


def test_backspace_line_collapse_and_save(tmp_dir: str, home_dir: str):
    target = os.path.join(tmp_dir, "collapse.txt")
    with open(target, "w") as f:
        f.write("hello \nworld\n")

    code, _ = run_pty_session(
        target,
        home_dir,
        [
            (b"\x1bOB", 0.05),  # Down arrow to line 2 col 0
            (b"\x7f", 0.08),    # Backspace merges line 2 into line 1
            (b"\x11s\n", 0.2),  # Save and exit
        ],
    )
    assert code == 0
    with open(target, "r") as f:
        content = f.read()
    assert content == "hello world\n", f"Unexpected collapsed content: {content!r}"


def test_ioc_background_fills_screen(tmp_dir: str):
    custom_home = os.path.join(tmp_dir, "bg_home")
    cfg_dir = os.path.join(custom_home, ".ioeditor")
    os.makedirs(cfg_dir, exist_ok=True)

    target = os.path.join(tmp_dir, "bg.txt")
    with open(target, "w") as f:
        f.write("hi\n")

    # 1. BLACK:background on xterm-256color should emit fixed true-black (48;5;16)
    with open(os.path.join(cfg_dir, "default_color.ioc"), "w") as f:
        f.write("YELLOW:;int\nBLACK:background\n")
    code, raw_black = run_pty_session(target, custom_home, [(b"\x11n", 0.15)])
    assert code == 0
    assert "48;5;16m" in raw_black, "Expected 256-color true black (48;5;16m) for BLACK:background"

    # 2. BLUE:background should emit ANSI blue (44m) across the window
    with open(os.path.join(cfg_dir, "default_color.ioc"), "w") as f:
        f.write("YELLOW:;int\nBLUE:background\n")
    code, raw_blue = run_pty_session(target, custom_home, [(b"\x11n", 0.15)])
    assert code == 0
    assert ";44m" in raw_blue or "[44m" in raw_blue, "Expected ANSI blue background escape from .ioc config"


def main():
    tmp_dir = tempfile.mkdtemp(prefix="ioeditor_pty_")
    home_dir = os.path.join(tmp_dir, "home")
    os.makedirs(home_dir, exist_ok=True)
    try:
        tests = [
            ("test_cli_usage", test_cli_usage),
            ("test_open_and_eof_bof_navigation", lambda: test_open_and_eof_bof_navigation(home_dir)),
            ("test_edit_enter_and_save", lambda: test_edit_enter_and_save(tmp_dir, home_dir)),
            ("test_select_and_paste_at_last_line", lambda: test_select_and_paste_at_last_line(tmp_dir, home_dir)),
            ("test_backspace_line_collapse_and_save", lambda: test_backspace_line_collapse_and_save(tmp_dir, home_dir)),
            ("test_ioc_background_fills_screen", lambda: test_ioc_background_fills_screen(tmp_dir)),
        ]
        print("Running ioeditor PTY integration tests:")
        for name, t in tests:
            print(f"  running {name}...")
            t()
        print(f"All {len(tests)} PTY integration tests passed!")
    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)


if __name__ == "__main__":
    main()
