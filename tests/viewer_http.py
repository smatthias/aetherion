"""Controlled graphical viewer transport test, not real model inference."""
import http.server
import json
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

class Handler(http.server.BaseHTTPRequestHandler):
    calls = 0
    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        context = data['messages'][1]['content']
        assert 'Hello from viewer' in context
        if Handler.calls == 1:
            assert 'Welcome to the world' in context
        Handler.calls += 1
        body = json.dumps({'choices':[{'message':{'content':json.dumps({'speech':'Welcome to the world','actions':[{'kind':'talk','target':1}]})}}], 'usage':{'prompt_tokens':200,'completion_tokens':20}}).encode()
        self.send_response(200)
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def log_message(self,*_): pass

with http.server.HTTPServer(('127.0.0.1',0),Handler) as server, tempfile.TemporaryDirectory() as temp:
    thread=threading.Thread(target=server.serve_forever,daemon=True)
    thread.start()
    try:
        image=Path(temp)/'viewer.ppm'
        first=Path(temp)/'first.aecp'
        second=Path(temp)/'second.aecp'
        cmd=[sys.argv[1],'--walk-model-capture',str(image),'fixture','1',str(server.server_port),'--memory']
        result=subprocess.run(cmd+['-',str(first)],text=True,capture_output=True,timeout=25)
        assert result.returncode==0 and 'Ada [local-http]: Welcome to the world' in result.stdout and 'conversations=1' in result.stdout and Handler.calls==1 and image.is_file() and first.is_file() and 'saved_memories=2' in result.stdout,result
        result=subprocess.run(cmd+[str(first),str(second)],text=True,capture_output=True,timeout=25)
        assert result.returncode==0 and Handler.calls==2 and second.is_file() and 'restored_memories=2' in result.stdout and 'saved_memories=4' in result.stdout,result
    finally:
        server.shutdown()
        thread.join()
