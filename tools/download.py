import hashlib
import io
import sys
import urllib.request
import zipfile
from pathlib import Path

BASE = "https://data.binance.vision/data/spot/monthly/klines"
SYMBOLS = ["BTCUSDT", "ETHUSDT"]
MONTHS = [(year, month) for year in range(2021, 2027) for month in range(1, 13) if (year, month) <= (2026, 11)]


def fetch(url):
    with urllib.request.urlopen(url, timeout=60) as response:
        return response.read()


def get_month(folder, symbol, year, month):
    name = f"{symbol}-1d-{year}-{month:02d}"
    if (folder / (name + ".csv")).exists():
        return False
    url = f"{BASE}/{symbol}/1d/{name}.zip"
    data = fetch(url)
    expected = fetch(url + ".CHECKSUM").decode().split()[0]
    if hashlib.sha256(data).hexdigest() != expected:
        raise RuntimeError("checksum mismatch: " + name)
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        content = archive.read(name + ".csv")
    (folder / (name + ".zip")).write_bytes(data)
    (folder / (name + ".csv")).write_bytes(content)
    return True


def main():
    folder = Path(sys.argv[1] if len(sys.argv) > 1 else "data/raw")
    folder.mkdir(parents=True, exist_ok=True)
    downloaded = 0
    skipped = 0
    for symbol in SYMBOLS:
        for year, month in MONTHS:
            if get_month(folder, symbol, year, month):
                downloaded += 1
            else:
                skipped += 1
    print("downloaded", downloaded, "skipped", skipped)


if __name__ == "__main__":
    main()
