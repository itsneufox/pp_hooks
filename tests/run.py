#!/usr/bin/env python3
"""Run the pp_hooks tests in a temporary localhost-only open.mp server."""

import argparse
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import time

LIBRARY = Path(__file__).resolve().parents[1]
WINDOWS = sys.platform == "win32"
EXECUTABLE = ".exe" if WINDOWS else ""
MODULE = ".dll" if WINDOWS else ".so"


def run_until_result(command, cwd, timeout=60):
    """Run the server and return (exit code, output).

    open.mp sometimes hangs while shutting down, so stop it if it is still running
    5 seconds after the tests printed their result. The exit code is 0 in that case.
    """
    log = Path(cwd) / "server-output.txt"
    with log.open("wb") as output:
        server = subprocess.Popen(command, cwd=cwd, stdin=subprocess.DEVNULL, stdout=output, stderr=subprocess.STDOUT)
        try:
            deadline = time.monotonic() + timeout
            finished = False
            while server.poll() is None and time.monotonic() < deadline:
                if not finished and b"_RESULT failures=" in log.read_bytes():
                    finished = True
                    deadline = time.monotonic() + 5
                time.sleep(0.1)
            stopped = server.poll() is None
        finally:
            if server.poll() is None:
                server.kill()
            server.wait()
    text = log.read_text(encoding="utf-8", errors="replace")
    if stopped and not finished:
        print(text)
        raise SystemExit(f"Test server did not finish within {timeout} seconds")
    return 0 if stopped else server.returncode, text


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--server-root", type=Path, required=True, help="open.mp installation containing omp-server, qawno, components and plugins")
    parser.add_argument("--include-dir", type=Path, action="append", default=[], help="additional compiler include directory (repeatable)")
    args = parser.parse_args()
    server_root = args.server_root.resolve()

    # Windows only allows symbolic links with special rights.
    link = shutil.copy if WINDOWS else os.symlink
    with tempfile.TemporaryDirectory(prefix="pp_hooks-", ignore_cleanup_errors=True) as temporary:
        runtime = Path(temporary)
        for directory in ("components", "plugins", "gamemodes"):
            (runtime / directory).mkdir()
        components = server_root / "components"
        if (components / "LINUX/default").is_dir():
            components = components / "LINUX/default"
        for component in components.glob(f"*{MODULE}"):
            link(component, runtime / "components" / component.name)
        for plugin in ("crashdetect", "PawnPlus"):
            link(server_root / "plugins" / f"{plugin}{MODULE}", runtime / "plugins" / f"{plugin}{MODULE}")
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as port_probe:
            port_probe.bind(("127.0.0.1", 0))
            port = port_probe.getsockname()[1]
        (runtime / "config.json").write_text(json.dumps({
            "name": "pp_hooks isolated tests",
            "announce": False,
            "max_players": 1,
            "network": {"bind": "127.0.0.1", "port": port},
            "pawn": {"legacy_plugins": ["crashdetect", "PawnPlus"], "main_scripts": ["hooks"], "side_scripts": []},
            "rcon": {"enable": False, "password": "isolated-test-only"},
        }, indent=2))

        environment = os.environ.copy()
        environment["LD_LIBRARY_PATH"] = str(server_root / "qawno")
        build = subprocess.run(
            [
                str(server_root / f"qawno/pawncc{EXECUTABLE}"), str(LIBRARY / "tests/hooks.pwn"), f"-i{LIBRARY}",
                *(f"-i{directory.resolve()}" for directory in args.include_dir),
                "-;+", "-(+", "-d3", "-Z+", f"-o{runtime / 'gamemodes/hooks.amx'}",
            ],
            cwd=server_root, env=environment, capture_output=True, text=True, timeout=60,
        )
        if build.returncode or "warning " in build.stdout + build.stderr:
            print(build.stdout + build.stderr)
            raise SystemExit("hooks.pwn failed to compile or produced warnings")
        returncode, output = run_until_result([str(server_root / f"omp-server{EXECUTABLE}")], runtime)
        if (
            returncode
            or "PP_HOOKS_TEST_RESULT failures=0" not in output
            or "FAIL:" in output
            or "Run time error" in output
            or "[Error]" in output
        ):
            print(output)
            raise SystemExit("FAILED")
        print("PASS")


if __name__ == "__main__":
    main()
