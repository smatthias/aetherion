"""Controlled two-turn HTTP fixture, not model inference."""
import http.server
import json
import subprocess
import sys
import threading

class Handler(http.server.BaseHTTPRequestHandler):
    calls = 0
    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        context = data['messages'][1]['content']
        Handler.calls += 1
        if Handler.calls == 1:
            assert 'My name is Pat' in context
            speech = 'Hello Pat'
        else:
            assert 'My name is Pat' in context and 'Hello Pat' in context and 'Do you remember me' in context
            speech = 'Yes, Pat'
        body = json.dumps({'choices':[{'message':{'content':json.dumps({'speech':speech,'actions':[{'kind':'talk','target':2}]})}}], 'usage':{'prompt_tokens':200,'completion_tokens':20}}).encode()
        self.send_response(200)
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def log_message(self,*_): pass

with http.server.HTTPServer(('127.0.0.1',0),Handler) as server:
    thread=threading.Thread(target=server.serve_forever,daemon=True)
    thread.start()
    try:
        result=subprocess.run([sys.argv[1],'fixture','1',str(server.server_port)],input='My name is Pat\nDo you remember me\n',text=True,capture_output=True,timeout=20)
        assert result.returncode==0 and 'speech=Hello Pat memories=2' in result.stdout and 'speech=Yes, Pat memories=4' in result.stdout and Handler.calls==2, result
    finally:
        server.shutdown()
        thread.join()
