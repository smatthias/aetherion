"""Loopback transport contract test, no actual language model or network service required."""
import http.server
import json
import subprocess
import sys
import threading

mode = sys.argv[2]
class Handler(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        assert self.path == '/v1/chat/completions' and data['model'] == 'fixture'
        assert data['max_tokens'] == 256 and data['stream'] is False
        assert 'visitor' in data['messages'][1]['content']
        action = {'kind': 'talk' if mode != 'unauthorized' else 'teleport', 'target': 2}
        content = 'not-json' if mode == 'malformed' else json.dumps({'speech': 'Hello visitor', 'actions': [action]})
        result = {'choices': [{'message': {'content': content}}], 'usage': {'prompt_tokens': 1025 if mode == 'budget' else 100, 'completion_tokens': 25}}
        body = json.dumps(result).encode()
        self.send_response(200)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def log_message(self, *_): pass

with http.server.HTTPServer(('127.0.0.1', 0), Handler) as server:
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        result = subprocess.run([sys.argv[1], 'fixture', '1', str(server.server_port)], capture_output=True, text=True, timeout=15)
        if mode == 'valid':
            assert result.returncode == 0 and 'speech=Hello visitor approved=1' in result.stdout, result
        else:
            assert result.returncode == 1 and 'approved=' not in result.stdout, result
    finally:
        server.shutdown()
        thread.join()
