#!/usr/bin/env python3
"""Looper PRD 0009: the listening page. Serves tools/audition.html and the rounds of
build/host/looper/audition/ (render_looper writes them) on http://127.0.0.1:8009, and saves Frederik's feedback at
once to spec/looper/prds/0009-feedback.json.

python3 tools/audition.py
"""
import json
import os
import re
import sys
import tempfile
import threading
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "tools" / "audition.html"
AUDIO = ROOT / "build" / "host" / "looper" / "audition"
FEEDBACK = ROOT / "spec/looper" / "prds" / "0009-feedback.json"
PORT = 8009
CHOICES = {"", "keep", "replace", "drop"}
MAX_BODY = 32 * 1024
MAX_TEXT = 4000
ROUND_DIR = re.compile(r"round-([1-9][0-9]?)")
lock = threading.Lock()


def rounds():
    found = []
    for d in AUDIO.iterdir() if AUDIO.is_dir() else []:
        m = ROUND_DIR.fullmatch(d.name)
        if m and (d / "manifest.json").is_file():
            found.append(int(m.group(1)))
    return sorted(found)


def manifest(n):
    return json.loads((AUDIO / f"round-{n}" / "manifest.json").read_text())


def load_feedback():
    if not FEEDBACK.exists():
        return {"version": 1, "entries": [], "proposals": []}
    return json.loads(FEEDBACK.read_text())


def save_feedback(data):
    fd, tmp = tempfile.mkstemp(dir=FEEDBACK.parent, prefix=".0009-feedback.", suffix=".tmp")
    with os.fdopen(fd, "w") as f:
        json.dump(data, f, indent=2, ensure_ascii=False)
        f.write("\n")
    os.replace(tmp, FEEDBACK)


def upsert(items, key, item):
    for i, old in enumerate(items):
        if all(old.get(k) == item[k] for k in key):
            items[i] = item
            return
    items.append(item)


def validate(body):
    """The posted change, checked against the round's manifest. Returns (kind, item) or raises ValueError."""
    if not isinstance(body, dict):
        raise ValueError("not an object")
    n = body.get("round")
    if not isinstance(n, int) or n not in rounds():
        raise ValueError("unknown round")
    text = body.get("text", "")
    if not isinstance(text, str) or len(text) > MAX_TEXT:
        raise ValueError("text")
    sections = manifest(n)["sections"]
    if body.get("kind") == "sample":
        samples = {s["id"]: s for sec in sections for s in sec["samples"]}
        sid, choice = body.get("sample"), body.get("choice", "")
        if sid not in samples or choice not in CHOICES:
            raise ValueError("sample or choice")
        return "entries", {"round": n, "sample": sid, "file": f"round-{n}/{samples[sid]['file']}",
                           "choice": choice, "text": text}
    if body.get("kind") == "proposal":
        sec = body.get("section")
        if sec not in {s["id"] for s in sections}:
            raise ValueError("section")
        return "proposals", {"round": n, "section": sec, "text": text}
    raise ValueError("kind")


class Handler(BaseHTTPRequestHandler):
    def local(self):
        """Another site in the browser must not read or write here (DNS rebinding, a cross-site POST)."""
        return self.headers.get("Host", "") in (f"127.0.0.1:{PORT}", f"localhost:{PORT}")

    def send(self, code, body, ctype="application/json; charset=utf-8", extra=None):
        data = body if isinstance(body, bytes) else json.dumps(body).encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(data)

    def do_HEAD(self):
        self.do_GET()

    def do_GET(self):
        if not self.local():
            return self.send(403, {"error": "host"})
        path = self.path.split("?", 1)[0]
        if path == "/":
            self.send(200, PAGE.read_bytes(), "text/html; charset=utf-8")
        elif path == "/api/state":
            rs = rounds()
            with lock:
                fb = load_feedback()
            self.send(200, {"rounds": rs, "manifests": {str(n): manifest(n) for n in rs}, "feedback": fb})
        elif path.startswith("/audio/"):
            self.audio(path[len("/audio/"):])
        else:
            self.send(404, {"error": "not found"})

    def audio(self, rel):
        parts = rel.split("/")
        if len(parts) != 2 or not ROUND_DIR.fullmatch(parts[0]) or not re.fullmatch(r"[A-Za-z0-9_.-]+\.wav", parts[1]):
            return self.send(404, {"error": "not found"})
        f = AUDIO / parts[0] / parts[1]
        if not f.is_file():
            return self.send(404, {"error": "not found"})
        data = f.read_bytes()
        size = len(data)
        rng = re.fullmatch(r"bytes=(\d*)-(\d*)", self.headers.get("Range", ""))
        if not rng or (not rng.group(1) and not rng.group(2)):
            return self.send(200, data, "audio/wav", {"Accept-Ranges": "bytes"})
        if rng.group(1):
            start = int(rng.group(1))
            end = min(int(rng.group(2)) if rng.group(2) else size - 1, size - 1)
        else:
            start, end = max(size - int(rng.group(2)), 0), size - 1
        if start > end or start >= size:
            return self.send(416, b"", "audio/wav", {"Content-Range": f"bytes */{size}"})
        self.send(206, data[start:end + 1], "audio/wav",
                  {"Accept-Ranges": "bytes", "Content-Range": f"bytes {start}-{end}/{size}"})

    def do_POST(self):
        if self.path != "/api/feedback":
            return self.send(404, {"error": "not found"})
        if not self.local() or self.headers.get("Content-Type", "").split(";")[0] != "application/json":
            return self.send(403, {"error": "host or content type"})
        length = int(self.headers.get("Content-Length") or 0)
        if length <= 0 or length > MAX_BODY:
            return self.send(413, {"error": "body size"})
        try:
            kind, item = validate(json.loads(self.rfile.read(length)))
        except (ValueError, json.JSONDecodeError) as e:
            return self.send(400, {"error": str(e)})
        with lock:
            fb = load_feedback()
            upsert(fb[kind], ("round", "sample") if kind == "entries" else ("round", "section"), item)
            save_feedback(fb)
        self.send(200, {"saved": datetime.now(timezone.utc).astimezone().isoformat(timespec="seconds")})

    def log_message(self, fmt, *args):
        if self.command == "POST":
            sys.stderr.write("%s\n" % (fmt % args))


if __name__ == "__main__":
    if not rounds():
        sys.exit("No round in build/host/looper/audition/: build and run render_looper first (firmware/looper/CLAUDE.md).")
    server = ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    print(f"Listening page: http://127.0.0.1:{PORT}  (rounds {rounds()}, feedback to {FEEDBACK.relative_to(ROOT)})")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
