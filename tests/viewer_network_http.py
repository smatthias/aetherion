"""Exercise the graphical background-activity scheduler against a controlled endpoint."""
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
        # Ada may visit 20; Ben may visit 21. Deliberately return 20 for both.
        reply = json.dumps({'speech':'', 'actions':[{'kind':'visit','target':20}]})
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
        root=Path(temp)
        def run(previous, output, steps):
            args=[sys.argv[1],'--world-network-model-capture',str(root/'world.ppm'),previous,str(output),str(steps),sys.argv[2],'earth',sys.argv[3],'fixture','1',str(server.server_port)]
            result=subprocess.run(args,text=True,capture_output=True,timeout=30)
            assert result.returncode==0,result
            assert output.read_bytes().startswith(b'AECWv006'),result
            return result.stdout
        first,second=root/'first.aecw',root/'second.aecw'
        out=run('-',first,150)
        assert 'model_activity_accepted=3' in out and 'model_activities=1' in out and 'activities=1' in out,out
        out=run(str(first),second,120)
        assert 'world_restored_tick=150' in out and 'model_activity_rejected' in out and 'model_activities=0' in out,out
        assert 'activities=1' in out and 'world_saved_tick=270' in out,out
        assert len(Handler.calls)==2 and 'Ada' in Handler.calls[0] and 'Ben' in Handler.calls[1] and all('Current environment: Temperature K=' in c for c in Handler.calls),Handler.calls
    finally:
        server.shutdown()
        thread.join()
