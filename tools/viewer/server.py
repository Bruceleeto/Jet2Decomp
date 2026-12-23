#!/usr/bin/env python3
"""The stage viewer: `make viewer`, then http://localhost:8020. Shows a stage's triangles, strips, groups and seams, and what
becomes of each triangle from where the camera is. Reads game/ and changes nothing.

    tools/viewer/server.py [port]"""
import json, sys, threading, webbrowser
from functools import lru_cache
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import stage

HERE = Path(__file__).resolve().parent
THREE = HERE.parent.parent / 'external' / 'three'
PAGES = {
    '/': (HERE / 'index.html', 'text/html; charset=utf-8'),
    '/view.js': (HERE / 'view.js', 'text/javascript'), '/measure.js': (HERE / 'measure.js', 'text/javascript'),
    '/three.module.min.js': (THREE / 'three.module.min.js', 'text/javascript'),
    '/three.core.min.js': (THREE / 'three.core.min.js', 'text/javascript'),
}
building = threading.Lock()

@lru_cache(3)
def built(name):
    return stage.build(name)

class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        path = self.path.split('?')[0]
        if path in PAGES: return self.send(PAGES[path][0].read_bytes(), PAGES[path][1])
        if path == '/stages': return self.send(json.dumps(sorted(stage.stage_files())).encode(), 'application/json')
        _, kind, *rest = path.split('/')
        if kind == 'stage' and len(rest) == 1 and rest[0] in stage.stage_files():
            with building: return self.send(built(rest[0]), 'application/octet-stream')
        if kind == 'texture' and len(rest) == 2 and rest[0] in stage.stage_files():
            found = stage.texture(rest[0], int(rest[1], 16))
            if found: return self.send(found[2], 'image/png')
        self.send_error(404)

    def send(self, data, kind):
        self.send_response(200)
        self.send_header('Content-Type', kind)
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-store')
        self.end_headers()
        self.wfile.write(data)

    def log_message(self, *_): pass

if __name__ == '__main__':
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8020
    server = ThreadingHTTPServer(('127.0.0.1', port), Handler)
    print(f'stage viewer: http://localhost:{port}  (ctrl-c stops it)', flush=True)
    if len(sys.argv) < 2: webbrowser.open(f'http://localhost:{port}')
    try: server.serve_forever()
    except KeyboardInterrupt: pass
