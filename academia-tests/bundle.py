import hashlib
import io
import tarfile
from pathlib import Path
import heatshrink2

bundles = list(Path("dist").rglob("*.tgz"))
assert len(bundles) == 1, bundles
bundle = bundles[0]
with tarfile.open(bundle) as archive:
    names = archive.getnames()
    for suffix in ("/update.fuf", ".dfu", "/resources.ths"):
        assert any(n.endswith(suffix) for n in names), (suffix, names)
    resource = archive.extractfile(next(n for n in names if n.endswith("/resources.ths"))).read()
assert resource[:5] == b"HSDS\x01"
data = heatshrink2.decompress(resource[7:], window_sz2=resource[5], lookahead_sz2=resource[6])
with tarfile.open(fileobj=io.BytesIO(data)) as content:
    for path in ("apps/USB/hid_usb.fap", "apps/Bluetooth/hid_ble.fap", "apps/Tools/academia.fap"):
        assert any(n.lstrip("./") == path for n in content.getnames()), path
        print("Verified", path)
print("SHA256", hashlib.sha256(bundle.read_bytes()).hexdigest())
