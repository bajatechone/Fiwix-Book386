"""Stage the network settings, audio applications and demos for a fresh preview."""

import math
import os
import shutil
import subprocess
import wave
from array import array


NETWORK = """\
NETWORKING=static
IPADDR=10.0.2.15
NETMASK=255.255.255.0
GATEWAY=10.0.2.2
GATEWAYDEV='dev eth0'
DNS1=10.0.2.3
"""
DEVICES = {"opl3": (240, 0), "covox": (241, 0), "dsp": (14, 3),
           "dsp1": (14, 19), "mixer": (14, 0)}


def build_audio(files, work, rootfs, tools, cache):
    sysroot = work / "sysroot"
    for directory in ("lib", "gcc"):
        (sysroot / directory).mkdir(parents=True)
    # debugfs restores the files but cannot set root ownership as an unprivileged user.
    for path, destination in (("/usr/i386-pc-fiwix/include", "sysroot"),
                              ("/usr/include/fiwix", "sysroot/include")):
        subprocess.run(["debugfs", "-R", f"rdump {path} {destination}", rootfs],
                       cwd=work, stderr=subprocess.DEVNULL, check=True)
    for header in ("stdio.h", "fiwix/errno.h"):
        if not (sysroot / "include" / header).is_file():
            raise ValueError(f"could not extract the Fiwix runtime header {header}")
    for source, directory, names in (
        ("/usr/i386-pc-fiwix/lib", "lib", ("crt0.o", "libc.a", "libm.a", "libnosys.a")),
        ("/usr/lib/gcc/i386-pc-fiwix/4.7.4", "gcc",
         ("libgcc.a", "crti.o", "crtbegin.o", "crtend.o", "crtn.o")),
    ):
        for name in names:
            target = sysroot / directory / name
            subprocess.run(["debugfs", "-R", f"dump {source}/{name} sysroot/{directory}/{name}", rootfs],
                           cwd=work, check=True)
            if not target.is_file() or not target.stat().st_size:
                raise ValueError(f"could not extract Fiwix runtime file {source}/{name}")

    env = os.environ | {
        "FIWIX_CC": str(tools / "preview/fiwix-gcc"), "FIWIX_SYSROOT": str(sysroot),
    }
    subprocess.run(["python3", "-B", tools / "build-mpg123.py", cache, files, work],
                   env=env, check=True)
    subprocess.run(["bash", tools / "build-audio-tools.sh", files / "usr/bin"], check=True)
    shutil.copy2(tools / "preview/book386-demo", files / "usr/bin")


def write_media(media, tools):
    media.mkdir(parents=True)
    subprocess.run(["python3", tools / "audio/tools/make-audition.py", media], check=True)
    rate = 44100
    stereo = array("h")
    for frequency in (440, 660):
        for index in range(rate):
            envelope = min(index, rate - index, rate // 50) / (rate // 50)
            value = int(12000 * envelope * math.sin(2 * math.pi * frequency * index / rate))
            stereo.extend((value, value))
    raw = stereo.tobytes()
    (media / "audition.raw").write_bytes(raw)
    wav_path = media / "audition.wav"
    with wave.open(str(wav_path), "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(rate)
        wav.writeframes(raw)
    subprocess.run(["lame", "--silent", "-m", "m", "--resample", "16", "-b", "32",
                    wav_path, media / "audition.mp3"], check=True)


def stage_preview(files, work, rootfs, tools, cache):
    build_audio(files, work, rootfs, tools, cache)
    write_media(files / "usr/share/book386", tools)

    network = files / "etc/default/network"
    network.parent.mkdir(parents=True)
    network.write_text(NETWORK, encoding="ascii")
    profile = files / "root/.bash_profile"
    profile.parent.mkdir()
    subprocess.run(["debugfs", "-R", f"dump /root/.bash_profile {profile.relative_to(work)}", rootfs],
                   cwd=work, check=True)
    with profile.open("a", encoding="ascii") as stream:
        stream.write("\nprintf '\\nBook386 preview: run book386-demo for audio and networking.\\n'\n")
