"""Exercise async visit proposals over the existing local HTTP adapter."""
import http.server
import json
import subprocess
import sys
import threading

mode = sys.argv[2]
requests = []
class Handler(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        requests.append(data)
        context = data['messages'][1]['content']
        assert self.path == '/v1/chat/completions' and data['model'] == 'fixture'
        assert data['max_tokens'] == 128 and 'authorized destination ID: 20' in context
        assert 'authorized destination ID: 20 21' not in context
        action = {'kind': 'visit', 'target': 20 if mode == 'valid' else 21}
        content = json.dumps({'speech': '', 'actions': [action]})
        body = json.dumps({'choices': [{'message': {'content': content}}], 'usage': {'prompt_tokens': 100, 'completion_tokens': 25}}).encode()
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
        result = subprocess.run([sys.argv[1], 'fixture', '1', str(server.server_port)], capture_output=True, text=True, timeout=16)
        assert len(requests) == 1, result
        if mode == 'valid':
            assert result.returncode == 0 and 'authorized_visit=20 destination_reached=1' in result.stdout, result
        else:
            assert result.returncode == 1 and 'activity rejected' in result.stderr and 'authorized_visit=' not in result.stdout, result
    finally:
        server.shutdown()
        thread.join()
