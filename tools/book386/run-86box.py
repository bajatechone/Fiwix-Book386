#!/usr/bin/env python3
"""Run a prepared VM with the project-local 86Box."""

import argparse
import configparser
import fcntl
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vm_dir", help="prepared VM folder containing 86box.cfg")
    parser.add_argument("emulator", type=Path)
    parser.add_argument("profile", choices=("book386", "existing"))
    parser.add_argument("--video", choices=("std", "gd5428"), default="std")
    args = parser.parse_args()
    if not args.vm_dir or not (Path(args.vm_dir) / "86box.cfg").is_file():
        parser.error("run make prepare-image first, or set VM_DIR to a folder with 86box.cfg")
    if not args.emulator.is_file() or not os.access(args.emulator, os.X_OK):
        parser.error("project 86Box executable not found; run make install-86box first")

    vm_dir = Path(args.vm_dir).resolve()
    emulator = args.emulator.resolve()
    command = [str(emulator), "-P", str(vm_dir), "-C"]
    disk = vm_dir / "FiwixOS-Book386.raw"
    disk_guard = None
    try:
        if disk.is_file():
            disk_guard = disk.open("rb")
            try:
                fcntl.flock(disk_guard, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                parser.error(f"disk image is in use: {disk}")

        if args.profile == "existing":
            launcher = vm_dir / "start-86box.py"
            if launcher.is_file():
                command = [sys.executable, str(launcher), "--exe", str(emulator)]
            else:
                command.append("86box.cfg")
            return subprocess.run(command, cwd=vm_dir).returncode

        config = configparser.ConfigParser(interpolation=None, strict=False)
        profile = Path(__file__).with_name("86box-book386.cfg")
        for path in (vm_dir / "86box.cfg", profile):
            with path.open(encoding="utf-8-sig") as stream:
                config.read_file(stream)
        if args.video == "gd5428":
            config["Video"]["gfxcard"] = "cl_gd5428_isa"
            config["Cirrus Logic GD5428 (ISA)"] = {"memory": "2048"}
            if not config.has_section("Input devices"):
                config.add_section("Input devices")
            config["Input devices"]["mouse_type"] = "ps2"

        disks = config["Hard disks"] if config.has_section("Hard disks") else {}
        if not disks.get("hdd_01_fn"):
            parser.error("set hdd_01_fn in 86box.cfg to a bootable IDE disk")
        for key, filename in disks.items():
            if key.endswith("_fn") and filename and not (vm_dir / filename).is_file():
                parser.error(f"disk image not found: {vm_dir / filename}")

        # Keep disk paths and BIOS state relative to the VM, and save changes
        # made by 86Box to a temporary config rather than overwriting the input.
        with tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", dir=vm_dir, prefix=".86box-run-", suffix=".cfg"
        ) as active:
            config.write(active)
            active.flush()
            return subprocess.run(command + [Path(active.name).name], cwd=vm_dir).returncode
    except (OSError, configparser.Error) as error:
        parser.error(str(error))
    except KeyboardInterrupt:
        return 130
    finally:
        if disk_guard is not None:
            disk_guard.close()


if __name__ == "__main__":
    sys.exit(main())
