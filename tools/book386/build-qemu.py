#!/usr/bin/env python3
"""Build and install an x86 QEMU with the Book386 OPL3 device locally."""

import argparse
import fcntl
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from downloads import verified_download


QEMU = "qemu-10.2.1"
QEMU_SHA256 = "a3717477d8e2c84d630bfffbc20f6cd3293eb45aa1e6dac6d0cc27689991c9e1"
NUKED_REVISION = "765ec962e473aeb767e4cba74ffdc8f588ffbfe8"
NUKED_FILES = {
    "opl3.c": "59eb873fdb6d52bc7977a0fcbb97c1bae03dd71cc88e3acddbcc01b7121bfe03",
    "opl3.h": "a84266b8d71a4929f15f573afbe407fd24310b77757d855835dacabf68763679",
    "LICENSE": "20c17d8b8c48a600800dfd14f95d5cb9ff47066a9641ddeab48dc54aec96e331",
}


def copy_if_changed(source, destination):
    if not destination.is_file() or source.read_bytes() != destination.read_bytes():
        shutil.copyfile(source, destination)


def build(workspace):
    archive = verified_download(workspace / "downloads", f"https://download.qemu.org/{QEMU}.tar.xz", QEMU_SHA256)
    source = workspace / QEMU
    if not source.exists():
        with tempfile.TemporaryDirectory(dir=workspace) as temporary:
            subprocess.run(["tar", "-xf", archive, "-C", temporary], check=True)
            (Path(temporary) / QEMU).rename(source)

    audio = source / "hw/audio"
    nuked = audio / "book386-nuked"
    nuked.mkdir(exist_ok=True)
    for name, sha256 in NUKED_FILES.items():
        url = f"https://raw.githubusercontent.com/nukeykt/Nuked-OPL3/{NUKED_REVISION}/{name}"
        downloaded = verified_download(workspace / "downloads/nuked-opl3", url, sha256)
        copy_if_changed(downloaded, nuked / name)
    copy_if_changed(Path(__file__).with_name("qemu-opl3.c"), audio / "book386-opl3.c")
    meson = audio / "meson.build"
    rule = "system_ss.add(when: 'CONFIG_ADLIB', if_true: files('book386-opl3.c', 'book386-nuked/opl3.c'))"
    if rule not in meson.read_text(encoding="utf-8"):
        with meson.open("a", encoding="utf-8") as stream:
            stream.write(f"\n{rule}\n")

    objects = workspace / f"{QEMU}-obj"
    objects.mkdir(exist_ok=True)
    prefix = workspace / "install"
    if not (objects / "build.ninja").is_file():
        subprocess.run(
            [source / "configure", f"--prefix={prefix}", "--target-list=i386-softmmu",
             "--without-default-features", "--enable-tcg", "--enable-pixman", "--enable-slirp",
             "--enable-sdl", "--audio-drv-list=sdl", "--disable-fdt", "--disable-docs",
             "--disable-tools", "--disable-werror"],
            cwd=objects, check=True,
        )
    subprocess.run(["ninja", "-j", os.environ.get("QEMU_JOBS", "4"), "install"], cwd=objects, check=True)
    print(f"QEMU: {prefix / 'bin/qemu-system-i386'}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workspace", type=Path)
    args = parser.parse_args()
    for tool in ("gcc", "ninja", "pkg-config", "tar"):
        if shutil.which(tool) is None:
            parser.error(f"{tool} is missing; see the local QEMU build prerequisites in README.md")
    for dependency in ("glib-2.0", "pixman-1", "slirp", "sdl2"):
        if subprocess.run(["pkg-config", "--exists", dependency]).returncode:
            parser.error(f"{dependency} development files are missing; see README.md")

    workspace = args.workspace.resolve()
    workspace.mkdir(parents=True, exist_ok=True)
    try:
        with (workspace / ".build-lock").open("w") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            build(workspace)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
