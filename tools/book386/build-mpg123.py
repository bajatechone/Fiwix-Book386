#!/usr/bin/env python3
"""Cross-build the fixed-point mpg123 player and stage its package files."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess

from downloads import verified_download


SOURCE = "mpg123-1.34.0"
SHA256 = "1973178986722c26d960ff706607fa409f657c06fba33b085cdf86e76a495e57"


def build(cache, payload, scratch, cc):
    macros = subprocess.check_output([cc, "-dM", "-E", "-"], input="", text=True)
    if not any(line.startswith("#define __fiwix__ ") for line in macros.splitlines()):
        raise ValueError("FIWIX_CC must compile for the Fiwix ABI")
    archive = verified_download(cache, f"https://www.mpg123.de/download/{SOURCE}.tar.bz2", SHA256)
    subprocess.run(["tar", "-xf", archive, "-C", scratch], check=True)
    source = scratch / SOURCE
    objects = scratch / "mpg123-obj"
    objects.mkdir()
    book386 = Path(__file__).resolve().parent
    port = book386 / "mpg123"
    subprocess.run(["patch", "--batch", "--fuzz=0", "-p1", "-i", port / "covox-default.patch"],
                   cwd=source, check=True)
    headers = objects / "include"
    (headers / "sys").mkdir(parents=True)
    (headers / "fiwix").mkdir()
    shutil.copyfile(port / "sys/soundcard.h", headers / "sys/soundcard.h")
    shutil.copyfile(book386.parents[1] / "include/fiwix/oss.h", headers / "fiwix/oss.h")
    env = os.environ | {
        "CC": cc,
        "CFLAGS": "-O2 -march=i386 -mno-mmx -mno-sse -fno-pie -fno-stack-protector"
                  " -ffunction-sections -fdata-sections",
        "CPPFLAGS": "-I./include",
        "LDFLAGS": "-Wl,--gc-sections",
    }
    configure = [
        source / "configure", "--host=i386-pc-fiwix", "--enable-static", "--disable-shared",
        "--disable-modules", "--with-cpu=i386_nofpu", "--with-audio=oss",
        "--with-default-audio=oss", "--disable-network", "--disable-buffer",
        "--disable-largefile", "--disable-moreinfo", "--disable-real", "--disable-32bit",
        "--enable-ntom", "--disable-equalizer",
        # Upstream's x86 sample-writing shortcut uses x87 even with i386_nofpu.
        "--disable-newoldwritesample",
    ]
    subprocess.run(configure, cwd=objects, env=env, check=True)
    jobs = os.environ.get("MPG123_JOBS") or subprocess.check_output(["nproc"], text=True).strip()
    subprocess.run(["make", "-j", jobs, "src/mpg123"], cwd=objects, env=env, check=True)
    binary = objects / "src/mpg123"
    with binary.open("rb") as stream:
        header = stream.read(20)
    if not header.startswith(b"\x7fELF\x01\x01\x01") or header[16:20] != b"\x02\x00\x03\x00":
        raise ValueError("expected a linked ELF32 i386 executable")
    headers = subprocess.check_output(["readelf", "-l", binary], text=True)
    if "INTERP" in headers or "DYNAMIC" in headers:
        raise ValueError("expected a statically linked executable for FiwixOS")
    destination = payload / "usr/bin/mpg123"
    destination.parent.mkdir(parents=True)
    subprocess.run(["strip", "--strip-unneeded", "-o", destination, binary], check=True)
    destination.chmod(0o755)
    license_dir = payload / "usr/share/licenses/mpg123"
    license_dir.mkdir(parents=True)
    for name in ("COPYING", "AUTHORS"):
        shutil.copyfile(source / name, license_dir / name)
    manpage = payload / "usr/share/man/man1/mpg123.1"
    manpage.parent.mkdir(parents=True)
    shutil.copyfile(source / "man1/mpg123.1", manpage)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("payload", type=Path)
    parser.add_argument("scratch", type=Path)
    args = parser.parse_args()
    cc = shutil.which(os.environ.get("FIWIX_CC", "i386-pc-fiwix-gcc"))
    if cc is None:
        parser.error("set FIWIX_CC to a Linux-hosted Fiwix cross-compiler with Newlib")
    try:
        build(args.cache.resolve(), args.payload.resolve(), args.scratch.resolve(),
              str(Path(cc).absolute()))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
