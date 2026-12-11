"""Graphical HTTP response -> actual local synthesis -> SDL dummy queue."""
import http.server
import json
import pathlib
import re
import subprocess
import sys
import tempfile
import threading


class Handler(http.server.BaseHTTPRequestHandler):
    calls = 0

    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        assert 'Hello from viewer' in data['messages'][1]['content']
        Handler.calls += 1
        body = json.dumps({'choices': [{'message': {'content': json.dumps({
            'speech': 'Welcome to the world', 'actions': [{'kind': 'talk', 'target': 1}]
        })}}], 'usage': {'prompt_tokens': 200, 'completion_tokens': 20}}).encode()
        self.send_response(200)
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_):
        pass


with http.server.HTTPServer(('127.0.0.1', 0), Handler) as server, tempfile.TemporaryDirectory() as temp:
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        image = pathlib.Path(temp) / 'voice.ppm'
        result = subprocess.run([sys.argv[1], '--voice-model-capture', str(image), 'fixture', '1',
                                 str(server.server_port), sys.argv[2]], capture_output=True, text=True, timeout=30)
        assert result.returncode == 0 and Handler.calls == 1 and image.is_file(), result
        assert 'Ada [local-http]: Welcome to the world' in result.stdout, result
        count = re.search(r'voice_queued_bytes=(\d+)', result.stdout)
        assert count and int(count[1]) > 0 and 'voice_queue_cleared=1' in result.stdout, result
        print(result.stdout)
    finally:
        server.shutdown()
        thread.join()
