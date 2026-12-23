import json
import os
import pathlib
import subprocess
import sys
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

root = pathlib.Path(__file__).resolve().parent
os.chdir(root)
exe = root / 'controller.exe'
ini = (root.parent / 'V1/config/selfie_light.ini').read_text()

def simulate(command):
    args = [exe]
    if 'mask' in command:
        mask = int(command['mask'])
        if not 0 <= mask <= 7:
            raise ValueError('Invalid pattern')
        args.append(str(mask))
    if len(args)==1 and 'previous' in command:
        prev = command['previous']
        if len(prev)!=4 or any(type(v)!=int for v in prev) or not 100<=prev[0]<=2000 or any(not 0<=v<=100 for v in prev[1:]):
            raise ValueError('Invalid previous settings')
        args.extend(map(str,prev))
    result = subprocess.run(args, input=command.get('ini', '').lstrip(chr(65279)), text=True, encoding='utf8',
                            capture_output=True, timeout=4)
    if result.returncode:
        raise ValueError(result.stderr[:500] or 'Controller failed')
    fields = result.stdout.split()
    if len(args) == 2:
        return [int(fields[0]), int(fields[1]), *fields[2:]]
    return list(map(float, fields))

def build_page(*, offline=False):
    traces = [simulate({'mask': i}) for i in range(8)]
    for i, (addr, data, clock, sda) in enumerate(traces):
        assert addr == 64 and data == 255 - i*32
        assert len(clock) == len(sda) == 41
    example = simulate({'ini': ini})[:8]
    assert example[:8] == [1000,80,60,60,600,60,60,600]
    page = pathlib.Path('index.template').read_text(encoding='utf8')
    for key, value in {'LIVE':json.dumps(not offline), 'DATA':json.dumps([traces, ini, example]),
                       'LAYOUT':pathlib.Path('layout.json').read_text(),
                       'MODEL':pathlib.Path('model.js').read_text(encoding='utf8'),
                       'APP':pathlib.Path('app.js').read_text(encoding='utf8')}.items():
        page = page.replace('@@'+key+'@@', value)
    return page.encode()

class Handler(BaseHTTPRequestHandler):
    def send(self, content, mime, status=200):
        self.send_response(status)
        self.send_header('Content-Type', mime+'; charset=utf-8')
        self.send_header('Cache-Control','no-store')
        self.send_header('Content-Length',str(len(content)))
        try:
            self.end_headers()
            self.wfile.write(content)
        except ConnectionError:
            # The browser may leave while a PWM sample is running.
            return

    def do_GET(self):
        if self.path.split('?')[0] == '/':
            self.send(page,'text/html')
        else:
            self.send_error(404)

    def do_POST(self):
        if self.path != '/simulate' or self.headers.get('Origin') != url or self.headers.get('Content-Type') != 'application/json':
            return self.send_error(403)
        try:
            size = int(self.headers.get('Content-Length','0'))
            if not 0 < size <= 16384:
                raise ValueError('Maximum request size is 16 KB')
            result = simulate(json.loads(self.rfile.read(size)))
            self.send(json.dumps(result).encode(),'application/json')
        except Exception as exc:
            self.send(str(exc).encode(),'text/plain',400)

if __name__ == '__main__':
    if '--export' in sys.argv:
        output = root.parent / 'Selfie-Aligner.html'
        output.write_bytes(build_page(offline=True))
        print('Created', output)
    else:
        page = build_page()
        server = ThreadingHTTPServer(('127.0.0.1',0),Handler)
        url = 'http://127.0.0.1:'+str(server.server_port)
        print('Selfie Aligner |',url,'| Close this window to stop.',flush=True)
        if '--headless' not in sys.argv:
            webbrowser.open(url)
        server.serve_forever()
