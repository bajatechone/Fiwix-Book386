#!/usr/bin/env python3
"""Prepare a bootable Book386 VM from the official FiwixOS 3.6 raw disk."""

import argparse
import configparser
import gzip
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from downloads import verified_download
from preview_image import install_preview


ARCHIVE_NAME = "FiwixOS-3.6-i386.raw.gz"
ARCHIVE_URL = f"https://www.fiwix.org/{ARCHIVE_NAME}"
ARCHIVE_SHA256 = "9ced6d763f8443733ba0b57bad9bd910d255d77557b8a5d87ee8aecad4f9a322"
IMAGE_NAME = "FiwixOS-Book386.raw"
SECTOR_SIZE = 512
BOOT_START, BOOT_SECTORS = 63, 17073
ROOT_START, ROOT_SECTORS = 17136, 2079504
GRUB_SRC = "https://raw.githubusercontent.com/mikaku/FiwixOS/v3.6/src"
GRUB_ARCHIVE_SHA256 = "4e1d15d12dbd3e9208111d6b806ad5a9857ca8850c47877d36575b904559260b"
GRUB_PATCH_SHA256 = "510b9c95b556c8d8a92cddf9f44e0ff58a41894b817806177882d73def9b5d2e"
PREVIEW_MARKER = ".book386-preview"

# CMOS settings for the pinned ICOP-6021 BIOS: primary IDE and LPT at 0x278.
# The RTC is synchronized by 86Box; the rest of the settings belong to this VM.
ICOP_CMOS = bytes.fromhex(
    "08ff19ff21ff0206122626027f800000 408df0c0018002003c2f00200810ffff "
    "3f00000000000000000043030303062c 003c20fefff000f00000000000000845 "
    "00000000000000000000000000000000 00006a000f5803a06d84900102800000 "
    "2111841017808000f0ff11ffffffffff ffffffffffffffffffffffffffffffff"
)


def build_vbe_stage2(work, cache, tools):
    archive = verified_download(cache, f"{GRUB_SRC}/grub-0.97.tar.gz", GRUB_ARCHIVE_SHA256)
    upstream_patch = verified_download(cache, f"{GRUB_SRC}/grub-0.97.patch", GRUB_PATCH_SHA256)
    subprocess.run(["tar", "-xzf", archive, "-C", work], check=True)
    source = work / "grub-0.97"
    for patch in (upstream_patch, tools / "boot/grub-0.97-banked-vbe.patch"):
        subprocess.run(["patch", "--batch", "--forward", "-p1", "-i", patch], cwd=source, check=True)

    # The parent Makefile exports flags for building the Fiwix kernel.
    env = os.environ.copy()
    for key in ("CC", "CPP", "CPPFLAGS", "CFLAGS", "LD", "LDFLAGS", "LIBS", "LANG", "MAKEFLAGS"):
        env.pop(key, None)
    env.update(
        CC="gcc -m32 -no-pie -Wl,--build-id=none",
        CFLAGS=(
            "-O2 -march=i386 -std=gnu89 -msoft-float -fcf-protection=none "
            "-fno-pie -fno-stack-protector -fcommon -fno-asynchronous-unwind-tables "
            "-fno-unwind-tables -fno-reorder-functions"
        ),
        LDFLAGS="-m32 -no-pie",
    )
    subprocess.run(
        [
            "./configure", "--build=i686-pc-linux-gnu", "--host=i686-pc-linux-gnu",
            "--disable-auto-linux-mem-opt", "--without-curses",
        ],
        cwd=source, env=env, check=True,
    )
    jobs = subprocess.check_output(["nproc"], text=True).strip()
    subprocess.run(["make", "-j", jobs, "-C", "stage2", "stage2"], cwd=source, env=env, check=True)
    return source / "stage2/stage2"


def install_kernel(image, work, root, stage2=None, preview=False):
    boot_offset = BOOT_START * SECTOR_SIZE
    boot_size = BOOT_SECTORS * SECTOR_SIZE
    with image.open("rb") as disk:
        mbr = disk.read(SECTOR_SIZE)
        if (
            len(mbr) != SECTOR_SIZE
            or mbr[510:] != b"\x55\xaa"
            or struct.unpack_from("<II", mbr, 454) != (BOOT_START, BOOT_SECTORS)
            or struct.unpack_from("<II", mbr, 470) != (ROOT_START, ROOT_SECTORS)
            or disk.seek(0, 2) != 1024**3
        ):
            raise ValueError("unexpected partition layout for the FiwixOS 3.6 disk")
        disk.seek(boot_offset)
        boot = work / "boot.ext2"
        boot.write_bytes(disk.read(boot_size))

    subprocess.run(
        ["debugfs", "-R", "dump /grub/menu.lst original-menu.lst", boot.name],
        cwd=work, check=True,
    )
    menu = (work / "original-menu.lst").read_text(encoding="utf-8")
    first_title = menu.index("\ntitle ") + 1
    entry = (
        "title Fiwix-Book386 (standard VGA)\n"
        "\troot (hd0,0)\n"
        "\tkernel /fiwix-book386 ro root=/dev/hda2 book386_cpu=386sx-40\n"
    )
    if stage2 is not None:
        gd5428 = (
            "title Fiwix-Book386 GD5428 VBE 640x480x16\n"
            "\troot (hd0,0)\n"
            "\tkernel /fiwix-book386 ro root=/dev/hda2 book386_cpu=386sx-40 gd5428_blt gd5428_glyphs\n"
            "\tvbeset 0x111\n"
        )
        entry = gd5428 + entry if preview else entry + gd5428
    elif preview:
        entry += (
            "title Fiwix-Book386 (QEMU VESA framebuffer 800x600x32)\n"
            "\troot (hd0,0)\n"
            "\tkernel /fiwix-book386 ro root=/dev/hda2 book386_cpu=386sx-40\n"
            "\tvbematch 800 600 32\n"
        )
    (work / "menu.lst").write_text(menu[:first_title] + entry + menu[first_title:], encoding="utf-8")
    shutil.copy(root / "fiwix", work / "fiwix-book386")
    shutil.copyfile(root / "System.map.gz", work / "System.map-book386.gz")

    files = [
        ("fiwix-book386", "/fiwix-book386"),
        ("System.map-book386.gz", "/System.map-book386.gz"),
        ("menu.lst", "/grub/menu.lst"),
    ]
    commands = ["rm /grub/menu.lst"]
    if stage2 is not None:
        shutil.copyfile(stage2, work / "stage2")
        commands.append("rm /grub/stage2")
        files.append(("stage2", "/grub/stage2"))
    for name, destination in files:
        commands.extend((f"write {name} {destination}", f"dump {destination} verify-{name}"))
    (work / "debugfs.cmds").write_text("\n".join(commands) + "\n", encoding="ascii")
    subprocess.run(["debugfs", "-w", "-f", "debugfs.cmds", boot.name], cwd=work, check=True)
    # debugfs can return success after a failed command; verify the actual writes.
    for name, destination in files:
        if (work / name).read_bytes() != (work / f"verify-{name}").read_bytes():
            raise ValueError(f"could not verify {destination} on the boot partition")
    subprocess.run(["e2fsck", "-fn", boot], check=True)

    with image.open("r+b") as disk, boot.open("rb") as partition:
        disk.seek(boot_offset)
        shutil.copyfileobj(partition, disk)


def write_vm_config(vm, tools, vbe, preview=False):
    config = configparser.ConfigParser(interpolation=None)
    with (tools / "86box-book386.cfg").open(encoding="utf-8") as profile:
        config.read_file(profile)
    if vbe:
        config["Video"]["gfxcard"] = "cl_gd5428_isa"
        config["Cirrus Logic GD5428 (ISA)"] = {"memory": "2048"}
        if not preview:
            # Match the original AAEON graphics test setup.
            config["Machine"].update(machine="sbc350a", cpu_family="i386sx")
            config["Ports (COM & LPT)"].update(
                lpt1_enabled="0", lpt1_device="none", lpt2_enabled="1", lpt2_device="lpt_dac"
            )
    config["Hard disks"] = {
        "hdd_01_fn": IMAGE_NAME,
        "hdd_01_ide_channel": "0:0",
        "hdd_01_parameters": "63, 16, 2080, 0, ide",
    }
    with (vm / "86box.cfg").open("w", encoding="utf-8") as stream:
        config.write(stream)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vm_dir", type=Path)
    parser.add_argument("--vbe", action="store_true", help="build and install GRUB with GD5428 VBE support")
    parser.add_argument("--preview", action="store_true", help="prepare a runnable emulator preview with audio demos")
    args = parser.parse_args()
    destination = args.vm_dir.absolute()
    profile = "gd5428" if args.vbe else "vga"
    if destination.exists() or destination.is_symlink():
        marker = destination / PREVIEW_MARKER
        if (args.preview and marker.is_file() and marker.read_text(encoding="ascii").strip() == profile
                and all((destination / name).is_file() for name in (IMAGE_NAME, "86box.cfg"))):
            print(f"Using existing preview {destination / IMAGE_NAME}")
            return
        parser.error(f"{destination} already exists; choose another VM_DIR")
    for tool in ("debugfs", "e2fsck"):
        if shutil.which(tool) is None:
            parser.error(f"{tool} is missing; install the e2fsprogs package")
    if args.vbe and shutil.which("patch") is None:
        parser.error("patch is missing; install patch and gcc-multilib for the GRUB build")
    if args.preview and any(shutil.which(tool) is None for tool in ("lame", "patch")):
        parser.error("the preview needs the lame MP3 encoder and patch")

    tools = Path(__file__).resolve().parent
    root = tools.parent.parent
    try:
        cache = root / "build/images/downloads"
        destination.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix=".book386-image-", dir=destination.parent) as temporary:
            work = Path(temporary)
            stage2 = build_vbe_stage2(work, cache, tools) if args.vbe else None
            archive = verified_download(cache, ARCHIVE_URL, ARCHIVE_SHA256)
            vm = work / "vm"
            vm.mkdir()
            image = vm / IMAGE_NAME
            print(f"Extracting {ARCHIVE_NAME}", flush=True)
            with gzip.open(archive, "rb") as compressed, image.open("wb") as disk:
                shutil.copyfileobj(compressed, disk, length=1024 * 1024)
            install_kernel(image, work, root, stage2, args.preview)
            write_vm_config(vm, tools, args.vbe, args.preview)
            if args.preview:
                install_preview(image, work, tools, root / "build/mpg123/downloads",
                                ROOT_START * SECTOR_SIZE, ROOT_SECTORS * SECTOR_SIZE)
                (vm / "nvr").mkdir()
                (vm / "nvr/icop6021.nvr").write_bytes(ICOP_CMOS)
                (vm / PREVIEW_MARKER).write_text(f"{profile}\n", encoding="ascii")
            subprocess.run(["mv", "-T", "--no-clobber", "--", vm, destination], check=True)
            if vm.exists():
                raise ValueError(f"{destination} already exists; choose another VM_DIR")
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))

    print(f"Prepared {destination / IMAGE_NAME}")


if __name__ == "__main__":
    main()
