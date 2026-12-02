"""Verify the extracted app's bundled backend lifecycle under Xvfb."""

from __future__ import annotations

import json
import os
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def wait_for(check, failure, process=None):
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        result = check()
        if result:
            return result
        if process is not None and process.poll() is not None:
            raise RuntimeError(f"QuickMusic exited with status {process.returncode}. {failure}")
        time.sleep(0.1)
    raise RuntimeError(failure)


def status(socket_path):
    try:
        with socket.socket(socket.AF_UNIX) as connection:
            connection.settimeout(2)
            connection.connect(str(socket_path))
            connection.sendall(b'{"command":"status","args":{}}\n')
            with connection.makefile("rb") as response:
                return json.loads(response.readline())
    except (FileNotFoundError, ConnectionRefusedError):
        return None


def window_id(pid):
    windows = subprocess.check_output(["wmctrl", "-lp"], text=True, timeout=3)
    for line in windows.splitlines():
        window, _, owner, *_ = line.split(maxsplit=3)
        if int(owner) == pid:
            return window
    return None


def smoke(app_path):
    with tempfile.TemporaryDirectory(prefix="quickmusic-smoke-") as directory:
        root = Path(directory)
        runtime = root / "runtime"
        runtime.mkdir(mode=0o700)
        socket_path = runtime / "muse-backend.sock"
        pid_file = root / "config/muse-backend/muse-backend.pid"
        env = {
            **os.environ,
            "XDG_CONFIG_HOME": str(root / "config"),
            "XDG_CACHE_HOME": str(root / "cache"),
            "XDG_RUNTIME_DIR": str(runtime),
            "QT_QPA_PLATFORM": "xcb",
            "QT_QUICK_BACKEND": "software",
        }
        wm = subprocess.Popen(["openbox"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        app = None
        try:
            wait_for(
                lambda: subprocess.run(
                    ["wmctrl", "-m"], check=False, stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL, timeout=3
                ).returncode == 0,
                "The X11 window manager did not start.",
            )
            app = subprocess.Popen([app_path], env=env)
            reply = wait_for(
                lambda: status(socket_path),
                "The bundled backend did not answer IPC.",
                process=app,
            )
            if reply.get("ok") is not True or "is_playing" not in reply.get("data", {}):
                raise RuntimeError("The bundled backend returned an invalid playback status.")
            backend_pid = int(pid_file.read_text())
            window = wait_for(lambda: window_id(app.pid), "QuickMusic did not open a window.")

            subprocess.run(["wmctrl", "-ic", window], check=True, timeout=3)
            if app.wait(timeout=15) != 0:
                raise RuntimeError("QuickMusic exited unsuccessfully.")
            wait_for(
                lambda: not pid_file.exists() and not socket_path.exists()
                and not Path(f"/proc/{backend_pid}").exists(),
                "The bundled backend did not shut down cleanly.",
            )
        finally:
            for process in (app, wm):
                if process is not None and process.poll() is None:
                    process.terminate()
                    try:
                        process.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait(timeout=5)
    print("QuickMusic launched the bundled backend, received IPC, and shut it down.")


if __name__ == "__main__":
    smoke(Path(sys.argv[1]).resolve(strict=True))
