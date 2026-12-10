"""Install common guest files and optional preview files in the ext2 root."""

import filecmp
import os
import re
import shutil
import subprocess

from preview_image import DEVICES as PREVIEW_DEVICES, stage_preview


SWAP_PAGE_SIZE = 4096
SWAP_PAGES = 16384
SWAP_MAGIC = b"FIWIX-SWAP-FILE-1\0"
DEVICES = PREVIEW_DEVICES | {"book386-gfx": (29, 31)}


def build_guest_program(output, tools, *sources, flags=()):
    output.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["gcc", "-m32", "-march=i386", "-O2", "-ffreestanding", "-fno-pie",
         "-fno-stack-protector", "-fcf-protection=none", "-nostdlib", "-no-pie",
         "-static", "-Wl,--build-id=none", "-I", tools.parent.parent / "include",
         *flags, tools / "guest/start.S", *sources, "-o", output],
        check=True,
    )


def stage_swap(files, work, rootfs, tools):
    build_guest_program(files / "usr/sbin/swapctl", tools, tools / "guest/swapctl.c")

    with (files / "swapfile").open("wb") as swap:
        # debugfs skips all-zero blocks when copying a file into ext2.
        # Keep every 4 KiB block backed by disk, including unused swap slots.
        block = bytes(SWAP_PAGE_SIZE - 1) + b"\x01"
        swap.write(SWAP_MAGIC + block[len(SWAP_MAGIC):])
        for _ in range(SWAP_PAGES - 1):
            swap.write(block)

    # Active file swap blocks raw access to this IDE disk, including fsck on /boot.
    startup_anchor = 'action "Mounting local filesystems" /bin/mount -a\n'
    startup = """\

if grep -q '^SwapBacking: off$' /proc/meminfo; then
	action "Activating Book386 swap file" /usr/sbin/swapctl on /swapfile
fi
"""
    shutdown_anchor = "# Unmount file systems.\n"
    shutdown = """\
if grep -q '^SwapBacking: file$' /proc/meminfo; then
	if ! /usr/sbin/swapctl off /swapfile; then
		echo "Book386 swap is still active; cannot remount root read-only."
		exit 1
	fi
fi

"""
    for name, anchor, replacement in (
        ("etc/rc.d/rc.sysinit", startup_anchor, startup_anchor + startup),
        ("etc/rc.d/init.d/halt", shutdown_anchor, shutdown + shutdown_anchor),
    ):
        target = files / name
        target.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["debugfs", "-R", f"dump /{name} {target.relative_to(work)}", rootfs],
                       cwd=work, check=True)
        contents = target.read_text(encoding="ascii")
        if contents.count(anchor) != 1:
            raise ValueError(f"could not locate the swap hook in /{name}")
        target.write_text(contents.replace(anchor, replacement), encoding="ascii")
        target.chmod(0o755)


def verify_swap(stat):
    if not all(re.search(field, stat) for field in (
        r"Type:\s+regular\s+Mode:\s+0600\b", r"User:\s+0\s+Group:\s+0\b",
        rf"\bSize:\s+{SWAP_PAGES * SWAP_PAGE_SIZE}\b", r"\bLinks:\s+1\b",
    )):
        raise ValueError("incorrect /swapfile inode metadata")

    logical = next_block = extents = 0
    for first, last, block, end in re.findall(r"\((\d+)(?:-(\d+))?\):(\d+)(?:-(\d+))?", stat):
        count = int(last or first) - int(first) + 1
        if int(first) != logical or int(end or block) != int(block) + count - 1:
            raise ValueError("unexpected hole or block mapping in /swapfile")
        if int(block) != next_block:
            extents += 1
        next_block = int(block) + count
        logical += count
    # Three unsigned int fields per extent; the kernel reserves one page.
    if logical != SWAP_PAGES or extents > SWAP_PAGE_SIZE // 12:
        raise ValueError("/swapfile does not fit the kernel's extent map")


def install_guest(image, work, tools, offset, size, cache):
    rootfs = work / "root.ext2"
    subprocess.run(["dd", f"if={image}", f"of={rootfs}", "bs=1M", f"skip={offset}",
                    f"count={size}", "iflag=skip_bytes,count_bytes", "status=none"], check=True)
    files = work / "guest"
    stage_swap(files, work, rootfs, tools)
    stage_preview(files, work, rootfs, tools, cache)
    build_guest_program(files / "usr/sbin/book386-desktop", tools,
                        tools / "guest/desktop-demo.c",
                        tools / "guest/desktop-files.c",
                        tools / "guest/desktop-dos.c",
                        tools / "guest/desktop-login.c",
                        tools.parent.parent / "drivers/video/font-lat9-8x16.c")
    build_guest_program(files / "usr/bin/book386-system-info", tools,
                        tools / "guest/system-info.c")
    build_guest_program(files / "usr/bin/book386-files", tools,
                        tools / "guest/files.c", tools / "guest/files-view.c")
    build_guest_program(files / "usr/bin/book386-dos", tools,
                        tools / "guest/dos-monitor.c", tools / "guest/dos-audio.c",
                        tools / "guest/dos-ems.c", tools / "guest/dos-vga.c",
                        tools / "guest/dos-dpmi.c",
                        tools / "audio/src/midiplay.c", flags=("-DBOOK386_LIVE_MIDI",))
    seat = files / "usr/sbin/book386-seat"
    shutil.copyfile(tools / "guest/book386-seat.sh", seat)
    seat.chmod(0o755)
    inittab = files / "etc/inittab"
    subprocess.run(["debugfs", "-R", f"dump /etc/inittab {inittab.relative_to(work)}", rootfs],
                   cwd=work, check=True)
    table = inittab.read_text(encoding="ascii")
    tty1 = "1:2345:respawn:/sbin/mingetty --noclear tty1\n"
    if table.count(tty1) != 1:
        raise ValueError("could not locate the tty1 service in /etc/inittab")
    inittab.write_text(table.replace(tty1, "1:2345:respawn:/usr/sbin/book386-seat\n"), encoding="ascii")

    def stat(destination):
        return subprocess.check_output(["debugfs", "-R", f"stat {destination}", rootfs],
                                       text=True, stderr=subprocess.DEVNULL,
                                       env=os.environ | {"LC_ALL": "C"})

    commands = []
    originals = []
    for path in sorted(files.rglob("*")):
        destination = "/" + path.relative_to(files).as_posix()
        exists = stat(destination).startswith("Inode:")
        if path.is_dir():
            if not exists:
                commands.append(f"mkdir {destination}")
            continue
        if exists:
            commands.append(f"rm {destination}")
        commands.append(f"write {path.relative_to(work)} {destination}")
        commands.append(f"dump {destination} verify-{len(originals)}")
        originals.append(path)
    commands.extend(f"set_inode_field /swapfile {field} {value}"
                     for field, value in (("mode", "0100600"), ("uid", 0), ("gid", 0)))

    commands.append("cd /dev")
    for name, (major, minor) in DEVICES.items():
        if not stat(f"/dev/{name}").startswith("Inode:"):
            commands.extend((f"mknod {name} c {major} {minor}",
                             f"set_inode_field {name} mode 020600"))
    patch = work / "guest.cmd"
    patch.write_text("\n".join(commands) + "\n", encoding="ascii")
    subprocess.run(["debugfs", "-w", "-f", patch, rootfs], cwd=work, check=True)
    for number, original in enumerate(originals):
        if not filecmp.cmp(original, work / f"verify-{number}", shallow=False):
            raise ValueError(f"could not verify /{original.relative_to(files)}")
    verify_swap(stat("/swapfile"))
    for name, (major, minor) in DEVICES.items():
        if f"Device major/minor number: {major}:{minor:02d}" not in stat(f"/dev/{name}"):
            raise ValueError(f"could not verify /dev/{name}")
    subprocess.run(["e2fsck", "-fn", rootfs], check=True)
    with image.open("r+b") as disk, rootfs.open("rb") as partition:
        disk.seek(offset)
        shutil.copyfileobj(partition, disk)
