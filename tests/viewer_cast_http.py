"""Verify distinct graphical NPC model contexts across processes (controlled HTTP)."""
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
        context = data['messages'][1]['content']
        self.calls.append(context)
        actor = 'Ada' if 'Identity: Ada' in context else 'Ben'
        body = json.dumps({'choices':[{'message':{'content':json.dumps({'speech':f'{actor} private reply','actions':[{'kind':'talk','target':1}]})}}], 'usage':{'prompt_tokens':200,'completion_tokens':20}}).encode()
        self.send_response(200)
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def log_message(self,*_): pass

with http.server.HTTPServer(('127.0.0.1',0),Handler) as server, tempfile.TemporaryDirectory() as temp:
    thread=threading.Thread(target=server.serve_forever,daemon=True)
    thread.start()
    try:
        root=Path(temp)
        def run(actor, previous, output):
            mode='--walk-model-capture' if actor=='Ada' else '--walk-model-ben-capture'
            args=[sys.argv[1],mode,str(root/'viewer.ppm'),'fixture','1',str(server.server_port),'--memory',previous,str(output)]
            result=subprocess.run(args,text=True,capture_output=True,timeout=25)
            assert result.returncode==0 and f'{actor} [local-http]: {actor} private reply' in result.stdout and output.is_file(),result
            return result.stdout
        first=root/'first.aecp';second=root/'second.aecp';third=root/'third.aecp'
        assert 'saved_memories=2' in run('Ada','-',first)
        assert 'saved_memories=2' in run('Ben',str(first),second)
        assert 'saved_memories=4' in run('Ada',str(second),third)
        assert len(Handler.calls)==3
        a,b,c=Handler.calls
        assert 'Identity: Ada' in a and 'Identity: Ben' in b and 'Identity: Ada' in c
        assert 'Ada private reply' not in b and 'Ben private reply' not in c and 'Ada private reply' in c
    finally:
        server.shutdown()
        thread.join()
