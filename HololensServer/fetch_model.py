"""Extract only the 480x640 Middlebury HITNet ONNX model from PINTO's archive."""
from hashlib import sha256
from pathlib import Path
from tarfile import open as open_tar
from tempfile import TemporaryFile
from urllib.request import urlopen

URL = "https://s3.ap-northeast-2.wasabisys.com/pinto-model-zoo/142_HITNET/resources.tar.gz"
MEMBER = "middlebury_d400/saved_model_480x640/model_float32_opt.onnx"
MODEL = Path(__file__).resolve().parent / "res/hitnet/onnx" / MEMBER
DIGEST = "846a33c7732746408b8f5b9a6cecb061aba7642428dc025ae2e33c0c79585de3"


def fetch():
    if MODEL.exists():
        if sha256(MODEL.read_bytes()).hexdigest() != DIGEST:
            raise FileExistsError(f"Refusing to overwrite a different model at {MODEL}")
        return
    print("Downloading HITNet from PINTO Model Zoo (420 MiB)", flush=True)
    with TemporaryFile() as archive:
        checksum = sha256()
        with urlopen(URL, timeout=120) as response:
            for chunk in iter(lambda: response.read(1024 * 1024), b""):
                archive.write(chunk)
                checksum.update(chunk)
        if checksum.hexdigest() != "6adb1ed9f226ed1682c4dec7b667cf4e3f81f71ac468a29635dd4c6578dd2da5":
            raise ValueError("Archive SHA-256 mismatch")
        archive.seek(0)
        with open_tar(fileobj=archive, mode="r:gz") as bundle:
            model = bundle.extractfile(MEMBER).read()
    if sha256(model).hexdigest() != DIGEST:
        raise ValueError("ONNX SHA-256 mismatch")
    MODEL.parent.mkdir(parents=True, exist_ok=True)
    with MODEL.open("xb") as output:
        output.write(model)


if __name__ == "__main__":
    fetch()
    print("Verified", MODEL)
