"""Cache upstream build inputs only after verifying their pinned checksums."""

import hashlib
from pathlib import Path
import shutil
import tempfile
import urllib.request


def verified_download(cache: Path, url: str, sha256: str) -> Path:
    cache.mkdir(parents=True, exist_ok=True)
    archive = cache / url.rsplit("/", 1)[-1]

    def verify(path):
        with path.open("rb") as file:
            checksum = hashlib.file_digest(file, "sha256").hexdigest()
        if checksum != sha256:
            raise ValueError(f"SHA-256 mismatch for {path}; expected {sha256}")

    if archive.exists():
        verify(archive)
    else:
        print(f"Downloading {url}", flush=True)
        with tempfile.TemporaryDirectory(dir=cache) as temporary:
            download = Path(temporary) / archive.name
            with urllib.request.urlopen(url, timeout=60) as response, download.open("wb") as file:
                shutil.copyfileobj(response, file, length=1024 * 1024)
            verify(download)
            download.replace(archive)
    return archive
