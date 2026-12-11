"""A complete graphical checkpoint carries committed model context across processes."""
import http.server
import json
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

class Handler(http.server.BaseHTTPRequestHandler):
    calls = []
    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        self.calls.append(data['messages'][1]['content'])
        reply = json.dumps({'speech': 'Persistent world reply', 'actions': [{'kind':'talk','target':1}]})
        body = json.dumps({'choices':[{'message':{'content':reply}}], 'usage':{'prompt_tokens':200,'completion_tokens':20}}).encode()
        self.send_response(200)
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def log_message(self,*_): pass

with http.server.HTTPServer(('127.0.0.1',0),Handler) as server, tempfile.TemporaryDirectory() as temp:
    thread = threading.Thread(target=server.serve_forever,daemon=True)
    thread.start()
    try:
        root = Path(temp)
        def run(previous, output, steps):
            args = [sys.argv[1], '--world-model-capture', str(root/'world.ppm'), previous, str(output), str(steps), 'fixture', '1', str(server.server_port)]
            result = subprocess.run(args,text=True,capture_output=True,timeout=25)
            assert result.returncode == 0 and 'Ada [local-http]: Persistent world reply' in result.stdout, result
            assert output.read_bytes().startswith(b'AECWv003'), result
            assert 'additional_buildings=1' in result.stdout, result
            return result.stdout
        first, second = root/'first.aecw', root/'second.aecw'
        assert 'world_saved_tick=120' in run('-',first,120)
        resumed = run(str(first),second,60)
        assert 'world_restored_tick=120' in resumed and 'world_saved_tick=180' in resumed
        assert len(Handler.calls)==2 and 'Persistent world reply' not in Handler.calls[0] and 'Persistent world reply' in Handler.calls[1]
    finally:
        server.shutdown()
        thread.join()
