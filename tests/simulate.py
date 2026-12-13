from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit
import argparse
import subprocess
import time

root = Path(__file__).resolve().parents[1]
exe = root / ".pio" / "native" / "events.exe"
assets = {"/": ("index.html", "text/html"), "/app.js": ("app.js", "application/javascript"),
          "/style.css": ("style.css", "text/css")}

def build():
    exe.parent.mkdir(exist_ok=True, parents=True)
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-Imain",
                    "tests/host.cpp", "-o", str(exe)], check=True, cwd=root)
    subprocess.run([str(exe)], check=True)

class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        path = urlsplit(self.path).path
        if path in assets:
            name, mime = assets[path]
            content = (root/"web"/name).read_bytes()
        elif path in ("/api/status", "/api/history"):
            mime = "application/json"
            now = self.server.fixed
            if now is None:
                now = int(time.monotonic()-self.server.started)
            args = [str(exe), str(now), str(self.server.quiet), str(self.server.cry)]
            if path == "/api/history":
                args.append("history")
            content = subprocess.check_output(args)
        else:
            return self.send_error(404)
        self.send_response(200)
        self.send_header("Content-Type", mime+"; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(content)))
        self.end_headers()
        self.wfile.write(content)

def server(port, quiet=8, cry=7):
    http = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    http.started = time.monotonic()
    http.fixed = None
    http.quiet, http.cry = quiet, cry
    return http

if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--quiet", type=int, default=8)
    p.add_argument("--cry", type=int, default=7)
    p.add_argument("--port", type=int, default=8080)
    p.add_argument("--test", action="store_true")
    args = p.parse_args()
    if min(args.quiet, args.cry) < 1:
        p.error("Durations must be positive")
    build()
    if not args.test:
        with server(args.port, args.quiet, args.cry) as app:
            print(f"SIMULATION ONLY http://127.0.0.1:{args.port}", flush=True)
            app.serve_forever()
