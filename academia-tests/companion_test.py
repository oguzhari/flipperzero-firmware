from pathlib import Path
from tempfile import TemporaryDirectory
import sys
import unittest
import types
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "companion"))
import academia as ac


class Tests(unittest.TestCase):
    def test_id(self):
        self.assertEqual(ac.parse_tag(b"Device type: NTAG\nUID: 04 AA BB 11\r\n"), "04AABB11")
        with self.assertRaises(ValueError):
            ac.parse_tag(b"No UID: ab cd ef 12")

    def test_panel(self):
        rows = ac.summary([dict(type="node", status="online", maxcpu=2, cpu=.2,
                                mem=1, maxmem=4), dict(type="qemu", status="running")], "now")
        self.assertEqual(rows[1:], ["Node 1/1  VM 1/1", "CPU 20% RAM 25%", "Disk --"])
        self.assertEqual(ac.clean("İşletme"), "Isletme")
        with self.assertRaises(ValueError):
            ac.summary([], "now")

    def test_sync(self):
        files = {"/ext/nfc/Mic.nfc": b"UID: 04 AA BB 11\n",
                 "/ext/academia/events.csv": b"12,13,0,start\n"}
        class Storage:
            def __init__(self, port):
                self.read = types.SimpleNamespace(until=None)
            def start(self): pass
            def stop(self): pass
            def exist_dir(self, path): return True
            def exist_file(self, path): return path in files
            def read_file(self, path): return files[path]
            def send_file(self, path, name): files[name] = Path(path).read_bytes()
        modules = {"flipper.storage": types.SimpleNamespace(FlipperStorage=Storage),
                   "serial.tools.list_ports": types.SimpleNamespace(comports=lambda: [])}
        with TemporaryDirectory() as tmp, patch.dict(sys.modules, modules), patch.dict(ac.os.environ, {"ACADEMIA_PVE_URL": ""}):
            root = Path(tmp)
            (root/"envanter.csv").write_text("uid,kod,urun,konum,durum\n04AABB11,M1,Mic,Ofis,Bosta\n")
            ac.sync("COM7", "Mic", root)
            self.assertEqual(files["/ext/academia/inventory.txt"], b"M1\nMic\nOfis\nBosta\n")
            self.assertTrue(next(root.glob("gozlem*")).read_bytes().endswith(b"12,13,0,start\n"))
            with self.assertRaises(ValueError):
                ac.sync("COM7", "../Mic", root)


if __name__ == "__main__":
    unittest.main()
