#!/usr/bin/env python3
"""Prepare a bootable Book386 VM from the official FiwixOS 3.6 raw disk."""

import argparse
import gzip
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import urllib.request


ARCHIVE_NAME = "FiwixOS-3.6-i386.raw.gz"
ARCHIVE_URL = f"https://www.fiwix.org/{ARCHIVE_NAME}"
ARCHIVE_SHA256 = "9ced6d763f8443733ba0b57bad9bd910d255d77557b8a5d87ee8aecad4f9a322"
IMAGE_NAME = "FiwixOS-Book386.raw"
SECTOR_SIZE = 512
BOOT_START, BOOT_SECTORS = 63, 17073
ROOT_START, ROOT_SECTORS = 17136, 2079504


def source_archive(cache):
    cache.mkdir(parents=True, exist_ok=True)
    archive = cache / ARCHIVE_NAME
    if not archive.exists():
        print(f"Downloading {ARCHIVE_URL}", flush=True)
        with tempfile.TemporaryDirectory(dir=cache) as temporary:
            download = Path(temporary) / ARCHIVE_NAME
            with urllib.request.urlopen(ARCHIVE_URL, timeout=60) as response, download.open("wb") as file:
                shutil.copyfileobj(response, file, length=1024 * 1024)
            verify_archive(download)
            download.replace(archive)
    else:
        verify_archive(archive)
    return archive


def verify_archive(archive):
    with archive.open("rb") as file:
        checksum = hashlib.file_digest(file, "sha256").hexdigest()
    if checksum != ARCHIVE_SHA256:
        raise ValueError(f"SHA-256 mismatch for {archive}; expected {ARCHIVE_SHA256}")


def install_kernel(image, work, root):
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
    (work / "menu.lst").write_text(menu[:first_title] + entry + menu[first_title:], encoding="utf-8")
    shutil.copy(root / "fiwix", work / "fiwix-book386")
    shutil.copyfile(root / "System.map.gz", work / "System.map-book386.gz")

    files = [
        ("fiwix-book386", "/fiwix-book386"),
        ("System.map-book386.gz", "/System.map-book386.gz"),
        ("menu.lst", "/grub/menu.lst"),
    ]
    commands = ["rm /grub/menu.lst"]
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vm_dir", type=Path)
    args = parser.parse_args()
    destination = args.vm_dir.absolute()
    for tool in ("debugfs", "e2fsck"):
        if shutil.which(tool) is None:
            parser.error(f"{tool} is missing; install the e2fsprogs package")
    if destination.exists() or destination.is_symlink():
        parser.error(f"{destination} already exists; choose another VM_DIR")

    tools = Path(__file__).resolve().parent
    root = tools.parent.parent
    try:
        archive = source_archive(root / "build/images/downloads")
        destination.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix=".book386-image-", dir=destination.parent) as temporary:
            work = Path(temporary)
            vm = work / "vm"
            vm.mkdir()
            image = vm / IMAGE_NAME
            print(f"Extracting {ARCHIVE_NAME}", flush=True)
            with gzip.open(archive, "rb") as compressed, image.open("wb") as disk:
                shutil.copyfileobj(compressed, disk, length=1024 * 1024)
            install_kernel(image, work, root)
            profile = (tools / "86box-book386.cfg").read_text(encoding="utf-8")
            (vm / "86box.cfg").write_text(
                profile + "\n[Hard disks]\n"
                f"hdd_01_fn = {IMAGE_NAME}\n"
                "hdd_01_ide_channel = 0:0\n"
                "hdd_01_parameters = 63, 16, 2080, 0, ide\n",
                encoding="utf-8",
            )
            subprocess.run(["mv", "-T", "--no-clobber", "--", vm, destination], check=True)
            if vm.exists():
                raise ValueError(f"{destination} already exists; choose another VM_DIR")
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))

    print(f"Prepared {destination / IMAGE_NAME}")


if __name__ == "__main__":
    main()
