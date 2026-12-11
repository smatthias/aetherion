"""Actual local file speech recognition -> controlled HTTP -> actual SDL queued reply."""
import http.server
import json
import pathlib
import re
import subprocess
import sys
import tempfile
import threading


class Handler(http.server.BaseHTTPRequestHandler):
    transcripts = []

    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        context = data['messages'][1]['content']
        matches = re.findall(r'Visitor: ([^\r\n]+)', context)
        assert matches and matches[-1].strip() and 'Hello from viewer' not in context
        Handler.transcripts.append(matches[-1])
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
        image = pathlib.Path(temp) / 'talk.ppm'
        audio = pathlib.Path(temp) / 'hello.wav'
        subprocess.run([sys.argv[2], '-v', 'en', '-s', '160', '-w', str(audio), 'Hello world'], check=True, timeout=15)
        result = subprocess.run([sys.argv[1], '--talk-model-capture', str(image), 'fixture', '1',
                                 str(server.server_port), sys.argv[3], sys.argv[4], str(audio), sys.argv[2]], capture_output=True, text=True, timeout=55)
        assert result.returncode == 0 and len(Handler.transcripts) == 1 and image.is_file(), result
        assert 'Ada [local-http]: Welcome to the world' in result.stdout, result
        assert re.search(r'voice_transcript_bytes=[1-9]\d*', result.stdout), result
        assert re.search(r'voice_queued_bytes=[1-9]\d*', result.stdout) and 'voice_queue_cleared=1' in result.stdout, result
        print('recognized:', Handler.transcripts[0])
        print(result.stdout)
    finally:
        server.shutdown()
        thread.join()
