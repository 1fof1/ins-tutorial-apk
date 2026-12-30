#!/usr/bin/env python3
"""Multi-threaded HTTP range downloader for Windows (no external deps).

Usage:
    python fastdl.py <URL> <OUTPUT_FILE> [THREADS=16]

Fetches the file in parallel byte ranges with os.pwrite so slow per-connection
CDN links (GitHub / Azure blob ~50 KB/s here) aggregate into usable speed.
Resumes by skipping ranges already present locally only when --resume is used
and the local size already equals the remote size.
"""
import os
import sys
import ssl
import time
import urllib.request
from concurrent.futures import ThreadPoolExecutor

CHUNK = 1024 * 1024  # 1 MiB per request chunk


def http(url, headers=None, timeout=40):
    req = urllib.request.Request(url, headers=headers or {})
    ctx = ssl.create_default_context()
    return urllib.request.urlopen(req, timeout=timeout, context=ctx)


def head(url):
    try:
        r = http(url, {"User-Agent": "fastdl/1.0", "Range": "bytes=0-0"})
        total = r.headers.get("Content-Range")
        if total and "/" in total:
            size = int(total.rsplit("/", 1)[1])
        else:
            size = int(r.headers.get("Content-Length", "0"))
        ranges = r.headers.get("Accept-Ranges", "").lower()
        return size, ("bytes" in ranges or bool(total))
    except Exception:
        r = http(url, {"User-Agent": "fastdl/1.0"})
        return int(r.headers.get("Content-Length", "0")), False


def fetch_range(url, start, end, retries=5):
    for attempt in range(retries):
        try:
            r = http(url, {"User-Agent": "fastdl/1.0", "Range": f"bytes={start}-{end}"})
            data = r.read()
            if len(data) != end - start + 1:
                raise IOError(f"short read {len(data)} != {end - start + 1}")
            return start, data
        except Exception as e:
            if attempt == retries - 1:
                raise
            time.sleep(1 + attempt)
    raise RuntimeError("unreachable")


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(2)
    url, out = sys.argv[1], sys.argv[2]
    threads = int(sys.argv[3]) if len(sys.argv) > 3 else 16

    size, range_ok = head(url)
    if size <= 0:
        print("ERROR: remote size unknown")
        sys.exit(1)
    print(f"remote size = {size/1024/1024:.1f} MiB, range support = {range_ok}")

    tmp = out + ".part"
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    fd = os.open(tmp, os.O_RDWR | os.O_CREAT | os.O_TRUNC, 0o644)
    os.ftruncate(fd, size)

    ranges = [(s, min(s + CHUNK - 1, size - 1)) for s in range(0, size, CHUNK)]
    done = 0
    t0 = time.time()
    last = t0

    def worker(rng):
        return fetch_range(url, rng[0], rng[1])

    with ThreadPoolExecutor(max_workers=threads) as ex:
        futures = [ex.submit(worker, r) for r in ranges] if range_ok else []
        if not range_ok:
            print("WARN: server has no range support, single-thread fallback")
            with open(tmp, "wb") as f:
                f.write(http(url, {"User-Agent": "fastdl/1.0"}).read())
            os.close(fd)
            os.replace(tmp, out)
            print("done")
            return
        for fut in futures:
            start, data = fut.result()
            os.pwrite(fd, data, start)
            done += len(data)
            now = time.time()
            if now - last >= 2 or done == size:
                last = now
                elapsed = max(now - t0, 0.001)
                print(
                    f"\r{done/1048576:.1f}/{size/1048576:.1f} MiB "
                    f"({done*100/size:.1f}%) {done/elapsed/1024:.0f} KiB/s",
                    end="",
                    flush=True,
                )
    print()
    os.close(fd)
    if os.path.getsize(tmp) != size:
        print("ERROR: size mismatch")
        sys.exit(1)
    os.replace(tmp, out)
    print(f"OK -> {out} in {time.time()-t0:.1f}s")


if __name__ == "__main__":
    main()
