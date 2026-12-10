#!/usr/bin/env python3
"""Build and install QEMU with the Book386 CPU, audio, graphics and network options."""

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
# Match the GD5428 ISA option ROM in build-86box.sh's pinned ROM set.
GD5428_ROM_URL = ("https://raw.githubusercontent.com/86Box/roms/"
                 "04c9e2cd5d6e4972bbaa496ec44340d24799a048/video/cirruslogic/5428.bin")
GD5428_ROM_SHA256 = "5923c0e8e37511a1d6257c808838261c5aa9ba52488acc8755498b29530172e4"
NUKED_REVISION = "765ec962e473aeb767e4cba74ffdc8f588ffbfe8"
NUKED_FILES = {
    "opl3.c": "59eb873fdb6d52bc7977a0fcbb97c1bae03dd71cc88e3acddbcc01b7121bfe03",
    "opl3.h": "a84266b8d71a4929f15f573afbe407fd24310b77757d855835dacabf68763679",
    "LICENSE": "20c17d8b8c48a600800dfd14f95d5cb9ff47066a9641ddeab48dc54aec96e331",
}


def copy_if_changed(source, destination):
    if not destination.is_file() or source.read_bytes() != destination.read_bytes():
        shutil.copyfile(source, destination)


def apply_source_patch(source, filename):
    patch = Path(__file__).with_name(filename).resolve()
    command = ["patch", "-p1", "--batch", "--fuzz=0", "--input", patch]
    if subprocess.run(command + ["--reverse", "--force", "--dry-run"],
                      cwd=source, stdout=subprocess.DEVNULL).returncode == 0:
        return
    subprocess.run(command + ["--forward", "--dry-run"], cwd=source, check=True)
    subprocess.run(command + ["--forward"], cwd=source, check=True)


def build_386sx_bios(source, workspace, jobs):
    roms = source / "roms"
    seabios = roms / "seabios"
    apply_source_patch(seabios, "seabios-386sx.patch")
    output = workspace / "seabios-386sx"
    output.mkdir(exist_ok=True)
    config = output / ".config"
    if not config.exists():
        shutil.copyfile(roms / "config.seabios-128k", config)
    command = ["make", "-C", seabios, f"OUT={output}/", f"KCONFIG_CONFIG={config}",
               "CC=gcc", "HOSTCC=gcc", "PYTHON=python3"]
    subprocess.run(command + ["oldnoconfig"], check=True)
    subprocess.run(command + ["-j", jobs], check=True)
    return output / "bios.bin"


def build(workspace):
    archive = verified_download(workspace / "downloads", f"https://download.qemu.org/{QEMU}.tar.xz", QEMU_SHA256)
    source = workspace / QEMU
    if not source.exists():
        with tempfile.TemporaryDirectory(dir=workspace) as temporary:
            subprocess.run(["tar", "-xf", archive, "-C", temporary], check=True)
            (Path(temporary) / QEMU).rename(source)

    apply_source_patch(source, "qemu-386sx.patch")
    apply_source_patch(source, "qemu-gd5428.patch")
    apply_source_patch(source, "qemu-sdl-keyup.patch")
    copy_if_changed(Path(__file__).with_name("qemu-rtl8019.c"),
                    source / "hw/net/book386-rtl8019.c")
    apply_source_patch(source, "qemu-rtl8019.patch")
    audio = source / "hw/audio"
    nuked = audio / "book386-nuked"
    nuked.mkdir(exist_ok=True)
    for name, sha256 in NUKED_FILES.items():
        url = f"https://raw.githubusercontent.com/nukeykt/Nuked-OPL3/{NUKED_REVISION}/{name}"
        downloaded = verified_download(workspace / "downloads/nuked-opl3", url, sha256)
        copy_if_changed(downloaded, nuked / name)
    copy_if_changed(Path(__file__).with_name("qemu-opl3.c"), audio / "book386-opl3.c")
    copy_if_changed(Path(__file__).with_name("qemu-covox.c"), audio / "book386-covox.c")
    meson = audio / "meson.build"
    rules = (
        "system_ss.add(when: 'CONFIG_ADLIB', if_true: files('book386-opl3.c', 'book386-nuked/opl3.c'))",
        "system_ss.add(when: 'CONFIG_ISAPC', if_true: files('book386-covox.c'))",
    )
    meson_text = meson.read_text(encoding="utf-8")
    for rule in rules:
        if rule not in meson_text:
            with meson.open("a", encoding="utf-8") as stream:
                stream.write(f"\n{rule}\n")

    objects = workspace / f"{QEMU}-obj"
    objects.mkdir(exist_ok=True)
    prefix = workspace / "install"
    jobs = os.environ.get("QEMU_JOBS") or subprocess.check_output(["nproc"], text=True).strip()
    bios = build_386sx_bios(source, workspace, jobs)
    gd5428_rom = verified_download(workspace / "downloads/cirrus", GD5428_ROM_URL, GD5428_ROM_SHA256)
    if not (objects / "build.ninja").is_file():
        subprocess.run(
            [source / "configure", f"--prefix={prefix}", "--target-list=i386-softmmu",
             "--without-default-features", "--enable-tcg", "--enable-pixman", "--enable-slirp",
             "--enable-sdl", "--audio-drv-list=sdl", "--disable-fdt", "--disable-docs",
             "--disable-tools", "--disable-werror"],
            cwd=objects, check=True,
        )
    subprocess.run(["ninja", "-j", jobs, "install"], cwd=objects, check=True)
    copy_if_changed(bios, prefix / "share/qemu/book386-bios-386sx.bin")
    copy_if_changed(gd5428_rom, prefix / "share/qemu/book386-gd5428-isa.rom")
    print(f"QEMU: {prefix / 'bin/qemu-system-i386'}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workspace", type=Path)
    args = parser.parse_args()
    for tool in ("gcc", "ninja", "patch", "pkg-config", "tar"):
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
