import asyncio
import json
import sys
import time
from pathlib import Path

import websockets

STREAMS = [
    "btcusdt@depth20@100ms",
    "btcusdt@aggTrade",
    "ethusdt@depth20@100ms",
    "ethusdt@aggTrade",
]
URL = "wss://stream.binance.com:9443/stream?streams=" + "/".join(STREAMS)


async def record(seconds, path):
    counts = {name: 0 for name in STREAMS}
    async with websockets.connect(URL) as socket:
        end = time.monotonic() + seconds
        with path.open("x") as out:
            while time.monotonic() < end:
                message = await asyncio.wait_for(socket.recv(), timeout=10)
                name = json.loads(message).get("stream")
                if name in counts:
                    out.write(str(time.time_ns() // 1000000) + " " + message + "\n")
                    counts[name] += 1
    return counts


def main():
    seconds = float(sys.argv[1]) if len(sys.argv) > 1 else 30.0
    folder = Path("data/live")
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / time.strftime("binance_%Y%m%d_%H%M%S.jsonl")
    counts = asyncio.run(record(seconds, path))
    print("saved", path)
    for name, count in counts.items():
        print(name, count)


if __name__ == "__main__":
    main()
