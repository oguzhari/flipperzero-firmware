"""Academia Companion. No credentials are stored on the Flipper."""
import csv
import json
import os
import queue
import re
import ssl
import sys
import tempfile
import threading
import unicodedata
import urllib.request
import webbrowser
from datetime import datetime
from pathlib import Path
from urllib.parse import urlsplit

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
HOME = Path.home() / "Academia"
ROOT = "/ext/academia"
PROFILES = {"Ders": ["https://sabis.sakarya.edu.tr/"],
            "Makale": ["https://scholar.google.com/", "https://www.zotero.org/"],
            "Toplantı": ["https://calendar.google.com/"],
            "Tez": ["https://www.overleaf.com/"]}


def clean(value):
    value = str(value).translate(str.maketrans("ıİ", "iI"))
    return unicodedata.normalize("NFKD", value).encode("ascii", "ignore").decode()


def tag_id(uid):
    uid = re.sub(r"[: -]", "", uid).upper()
    if not re.fullmatch(r"(?:[0-9A-F]{2}){4,10}", uid):
        raise ValueError("Geçersiz etiket kimliği")
    return uid


def parse_tag(raw):
    match = re.search(rb"(?m)^UID: *([a-fA-F0-9 ]+)\r?$", raw)
    if not match:
        raise ValueError("UID bulunamadı")
    return tag_id(match[1].decode())


def inventory(path, uid):
    with path.open(encoding="utf-8-sig", newline="") as f:
        rows = [r for r in csv.DictReader(f) if tag_id(r["uid"]) == uid]
    if len(rows) > 1:
        raise ValueError("Aynı UID birden fazla satırda")
    if not rows:
        return ["Etiket kayitsiz", uid]
    r = rows[0]
    return [r[k] for k in ("kod", "urun", "konum", "durum")]


def summary(resources, stamp):
    nodes = [r for r in resources if r.get("type") == "node"]
    vms = [r for r in resources if r.get("type") in ("qemu", "lxc")]
    if not nodes:
        raise ValueError("Sunucu bilgisi yok. API okuma yetkisini denetleyin.")
    def percent(field):
        cap = sum(r.get("max" + field, 0) for r in nodes)
        if not cap:
            return "--"
        n = sum(r.get(field, 0) * (r.get("maxcpu", 0) if field == "cpu" else 1) for r in nodes)
        return f"{100*n/cap:.0f}%"
    online = sum(r.get("status") == "online" for r in nodes)
    running = sum(r.get("status") == "running" for r in vms)
    return [stamp, f"Node {online}/{len(nodes)}  VM {running}/{len(vms)}",
            "CPU " + percent("cpu") + " RAM " + percent("mem"), "Disk " + percent("disk")]


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args):
        raise ValueError("Proxmox yönlendirmesi engellendi")


def proxmox():
    base = os.environ["ACADEMIA_PVE_URL"].rstrip("/")
    url = urlsplit(base)
    if url.scheme != "https" or not url.hostname or url.username or url.path or url.query or url.fragment:
        raise ValueError("HTTPS sunucu adresi gerekli")
    ctx = ssl.create_default_context(cafile=os.getenv("ACADEMIA_PVE_CA"))
    opener = urllib.request.build_opener(NoRedirect(), urllib.request.HTTPSHandler(context=ctx))
    req = urllib.request.Request(base + "/api2/json/cluster/resources",
        headers={"Authorization": "PVEAPIToken=" + os.environ["ACADEMIA_PVE_TOKEN"]})
    with opener.open(req, timeout=8) as r:
        return summary(json.load(r)["data"], datetime.now().strftime("%d.%m.%y %H:%M"))


def sync(port, label, folder):
    if sys.stdout is None:
        sys.stdout = open(os.devnull, "w")
    from flipper.storage import FlipperStorage
    from serial.tools.list_ports import comports
    if not port:
        ports = [p.device for p in comports() if (p.vid, p.pid) == (0x0483, 0x5740)
                 and "flipper" in str(p.description).lower() + str(p.manufacturer).lower() + str(p.serial_number).lower()]
        if len(ports) != 1:
            raise ValueError("Flipper seri portunu girin. qFlipper ve USB Remote kapalı olmalı.")
        port = ports[0]
    if not re.fullmatch(r"COM[1-9]\d*|/dev/(?:cu\.|tty)[\w.-]+", port):
        raise ValueError("Geçersiz seri port")
    if label and not re.fullmatch(r"[A-Za-z0-9_-]{1,32}", label):
        raise ValueError("Etiket adı yalnızca harf, rakam, alt çizgi ve tire içerebilir.")
    messages = []
    dev = FlipperStorage(port)
    original = dev.read.until
    def bounded(eol="\n", cut_eol=True, timeout=None):
        return original(eol, cut_eol, timeout or 10)
    dev.read.until = bounded
    def send(name, rows):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / name
            data = "\n".join(clean(" ".join(row.split()))[:21] for row in rows[:4]) + "\n"
            path.write_bytes(data.encode("ascii"))
            remote = ROOT + "/" + name
            dev.send_file(str(path), remote)
            if dev.read_file(remote) != path.read_bytes():
                raise IOError("Aktarım doğrulanamadı")
    try:
        dev.start()
        if not dev.exist_dir(ROOT):
            dev.mkdir(ROOT)
        events = ROOT + "/events.csv"
        if dev.exist_file(events):
            data = bytes(dev.read_file(events))
            folder.mkdir(parents=True, exist_ok=True)
            dest = folder / datetime.now().strftime("gozlem-%Y%m%d-%H%M%S-%f.csv")
            with dest.open("xb") as out:
                out.write(b"rtc_s,start_tick,elapsed_ms,event\n" + data)
            messages.append(str(dest))
        else:
            messages.append("Gözlem kaydı yok")
        if label:
            uid = parse_tag(dev.read_file("/ext/nfc/" + label + ".nfc"))
            rows = inventory(folder / "envanter.csv", uid)
            send("inventory.txt", rows)
            messages.append(" / ".join(rows))
        if os.getenv("ACADEMIA_PVE_URL"):
            rows = proxmox()
            send("server.txt", rows)
            messages.append(" / ".join(rows))
    finally:
        dev.stop()
    return "\n".join(messages)


def main():
    import tkinter as tk
    from tkinter import ttk
    HOME.mkdir(exist_ok=True)
    for name, data in [("envanter.csv", "uid,kod,urun,konum,durum\n"),
                       ("profiller.json", json.dumps(PROFILES, ensure_ascii=False, indent=2))]:
        if not (HOME / name).exists():
            (HOME / name).write_text(data, encoding="utf-8")
    root = tk.Tk()
    root.title("Academia Companion")
    root.minsize(535, 410)
    body = ttk.Frame(root, padding=24)
    body.pack(fill="both", expand=True)
    ttk.Label(body, text="Academia", font=("Segoe UI", 22, "bold")).pack(anchor="w")
    ttk.Label(body, text="USB eşitleme    /    Flipper Zero 1.5.1").pack(anchor="w", pady=(0,16))
    def field(text):
        ttk.Label(body, text=text).pack(anchor="w")
        entry = ttk.Entry(body)
        entry.pack(fill="x", pady=(2,9))
        return entry
    port = field("Seri port   ·   Otomatik seçim için boş bırakın")
    label = field("Kayıtlı envanter etiketi   ·   İsteğe bağlı, .nfc uzantısı olmadan")
    msg = tk.StringVar(value="USB Remote ve qFlipper kapalıyken eşitleyin.")
    jobs = queue.Queue()
    def worker(a, b):
        try:
            jobs.put(sync(a, b, HOME))
        except Exception as exc:
            jobs.put("Eşitleme hatası  ·  " + str(exc))
    def poll():
        try:
            msg.set(jobs.get_nowait())
            button.configure(state="normal")
        except queue.Empty:
            root.after(200, poll)
    def start():
        button.configure(state="disabled")
        msg.set("Eşitleniyor…")
        threading.Thread(target=worker, args=(port.get().strip(), label.get().strip()), daemon=True).start()
        poll()
    button = ttk.Button(body, text="Gözlemleri al ve panelleri güncelle", command=start)
    button.pack(fill="x")
    ttk.Label(body, textvariable=msg, wraplength=475).pack(anchor="w", pady=12)
    ttk.Separator(body).pack(fill="x", pady=6)
    ttk.Label(body, text="Çalışma profilleri").pack(anchor="w")
    bar = ttk.Frame(body)
    bar.pack(fill="x", pady=6)
    def launch(name):
        try:
            urls = json.loads((HOME/"profiller.json").read_text(encoding="utf-8-sig"))[name]
            if not isinstance(urls, list) or not all(isinstance(u, str) and u.startswith("https://") for u in urls):
                raise ValueError("Yalnızca HTTPS bağlantıları kullanılabilir")
            for url in urls:
                webbrowser.open_new_tab(url)
        except Exception as exc:
            msg.set(str(exc))
    for key, name in enumerate(PROFILES, start=5):
        root.bind(f"<F{key}>", lambda event, n=name: launch(n))
        ttk.Button(bar, text=f"F{key}  {name}", command=lambda n=name: launch(n)).pack(side="left", padx=2)
    ttk.Button(body, text="Kayıt ve ayar klasörü", command=lambda: webbrowser.open(HOME.as_uri())).pack(anchor="w")
    root.mainloop()


if __name__ == "__main__":
    main()
