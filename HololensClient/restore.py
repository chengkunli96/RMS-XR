"""Restore the pinned third-party components before opening the project in Unity."""
from hashlib import sha256
from io import BytesIO
from pathlib import Path, PurePosixPath
from urllib.request import urlopen
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent
FEED = "https://pkgs.dev.azure.com/aipmr/MixedReality-Unity-Packages/_packaging/Unity-packages/npm/registry"
CAMERA = (
    "https://raw.githubusercontent.com/EnoxSoftware/HoloLensCameraStream/"
    "1b7b357538644b5c7d38e55b61af8831fef7412e/HoloLensVideoCaptureExample/Assets/CamStream/Plugins"
)
UNITY = [
    ("openxr", "1.2.1", "872995c001ab323f00d0478ece07e70a7f49bcbffaf86837426ee63e3992e190"),
    ("toolkit.foundation", "2.7.3", "017679fd7318c6e22317b40e9ef9a530b36384a580d037bce8e913b310051c86"),
    ("toolkit.standardassets", "2.7.3", "2b15259a3faec69b3181297111713b3b19e31bff3d59be75fda43722ea34ae5b"),
]
NUGET = [
    ("Microsoft.MixedReality.QR", "0.5.3037", "befd4fa2fa1ab4dc5c301f03327373ac63d92fcabec77a6f8ea78d51fe7017e9"),
    ("Microsoft.VCRTForwarders.140", "1.0.5", "7a50e6e550fdc0ce39954c125ebfb48681bb23acebf593ec1143c72f224d36a6"),
]
PLUGINS = [
    ("HoloLensCameraStream.dll", "cde88905ccd726b5389fc78f9fff119cb0204f1bc58330c116f661b9169af543"),
    ("WSA/HoloLensCameraStream.dll", "8b3dd6f0ab876597ac52fbe956be96a2290c7bf1923cee931b1d00cc7a2a0af8"),
]


def download(url, digest):
    print("Fetching", url.rsplit("/", 1)[-1], flush=True)
    with urlopen(url, timeout=90) as response:
        data = response.read()
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"SHA-256 mismatch for {url}")
    return data


def install(path, data):
    if path.exists():
        if path.read_bytes() != data:
            raise FileExistsError(f"Local file differs, inspect before replacing it: {path}")
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def restore():
    for component, version, digest in UNITY:
        package = "com.microsoft.mixedreality." + component
        filename = f"{package}-{version}.tgz"
        install(ROOT / "Packages/MixedReality" / filename, download(f"{FEED}/{package}/-/{filename}", digest))

    for name, version, digest in NUGET:
        package = f"{name}.{version}"
        url = f"https://api.nuget.org/v3-flatcontainer/{name.lower()}/{version}/{package.lower()}.nupkg"
        dest = ROOT / "Assets/Packages" / package
        with ZipFile(BytesIO(download(url, digest))) as archive:
            for member in archive.namelist():
                if member.endswith("/") or not member.startswith(("Unity/", "lib/unity/", "LICENSE")):
                    continue
                if ".." in PurePosixPath(member).parts or "\\" in member or ":" in member:
                    raise ValueError(f"Unsafe package path {member}")
                install(dest / member, archive.read(member))

    for path, digest in PLUGINS:
        install(ROOT / "Assets/Plugins" / path, download(f"{CAMERA}/{path}", digest))
    print("Dependencies restored. Import TMP Essential Resources in Unity before opening the scene.")


if __name__ == "__main__":
    restore()
