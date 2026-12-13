#!/usr/bin/env python3
"""Run the pp-hooks tests in a temporary localhost-only open.mp server."""

import argparse
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile

LIBRARY = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--server-root", type=Path, required=True, help="open.mp installation containing omp-server, qawno, components and plugins")
    parser.add_argument("--include-dir", type=Path, action="append", default=[], help="additional compiler include directory (repeatable)")
    args = parser.parse_args()
    server_root = args.server_root.resolve()

    with tempfile.TemporaryDirectory(prefix="pp-hooks-") as temporary:
        runtime = Path(temporary)
        for directory in ("components", "plugins", "gamemodes"):
            (runtime / directory).mkdir()
        for component in (server_root / "components/LINUX/default").glob("*.so"):
            (runtime / "components" / component.name).symlink_to(component)
        for plugin in ("crashdetect", "PawnPlus"):
            (runtime / "plugins" / f"{plugin}.so").symlink_to(server_root / "plugins" / f"{plugin}.so")
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as port_probe:
            port_probe.bind(("127.0.0.1", 0))
            port = port_probe.getsockname()[1]
        (runtime / "config.json").write_text(json.dumps({
            "name": "pp-hooks isolated tests",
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
                str(server_root / "qawno/pawncc"), str(LIBRARY / "tests/hooks.pwn"), f"-i{LIBRARY}",
                *(f"-i{directory.resolve()}" for directory in args.include_dir),
                "-;+", "-(+", "-d3", "-Z+", f"-o{runtime / 'gamemodes/hooks.amx'}",
            ],
            cwd=server_root, env=environment, capture_output=True, text=True, timeout=60,
        )
        if build.returncode or "warning " in build.stdout + build.stderr:
            print(build.stdout + build.stderr)
            raise SystemExit("hooks.pwn failed to compile or produced warnings")
        try:
            run = subprocess.run(
                [str(server_root / "omp-server")], cwd=runtime,
                capture_output=True, text=True, errors="replace", timeout=30,
            )
        except subprocess.TimeoutExpired as error:
            print(error.stdout or "")
            raise SystemExit("Test server did not finish within 30 seconds") from error
        output = run.stdout + run.stderr
        if (
            run.returncode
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
