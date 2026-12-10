#!/usr/bin/python3
"""Local-only NEBULA ANNA bridge. No arbitrary shell execution."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse
import json, os, subprocess, time
HOST, PORT = '127.0.0.1', 8765
WEB = Path('/usr/share/nebula-anna')
AUDIT = Path.home() / '.local/state/nebula-anna/audit.jsonl'
APPS = {'files':['dolphin'],'terminal':['konsole'],'settings':['systemsettings'],'software':['plasma-discover'],'editor':['kate'],'browser':['firefox-esr']}
def audit(event, detail):
 AUDIT.parent.mkdir(parents=True, exist_ok=True)
 with AUDIT.open('a', encoding='utf-8') as f: f.write(json.dumps({'time':int(time.time()),'event':event,'detail':detail},ensure_ascii=False)+'\n')
def status():
 def read(args):
  try:
   p=subprocess.run(args,capture_output=True,text=True,timeout=3,check=False); return (p.stdout or p.stderr).strip()[:300]
  except Exception: return 'unavailable'
 return {'assistant':'ANNA','mode':'autonomous-limited','status':'online','os':read(['/usr/bin/lsb_release','-ds']) if Path('/usr/bin/lsb_release').exists() else 'Debian','kernel':read(['/usr/bin/uname','-r']),'desktop':os.environ.get('XDG_CURRENT_DESKTOP','KDE Plasma'),'capabilities':['system_status','launch_approved_apps'],'limitations':['AI brain not connected','voice not connected','full 3D avatar not connected','privileged actions disabled']}
class Handler(BaseHTTPRequestHandler):
 server_version='NEBULA-ANNA/0.1'
 def send_json(self, code, obj):
  data=json.dumps(obj,ensure_ascii=False).encode(); self.send_response(code); self.send_header('Content-Type','application/json; charset=utf-8'); self.send_header('Content-Length',str(len(data))); self.send_header('Cache-Control','no-store'); self.send_header('X-Content-Type-Options','nosniff'); self.end_headers(); self.wfile.write(data)
 def do_GET(self):
  path=urlparse(self.path).path
  if path=='/':
   data=(WEB/'index.html').read_bytes(); self.send_response(200); self.send_header('Content-Type','text/html; charset=utf-8'); self.send_header('Content-Length',str(len(data))); self.send_header('Content-Security-Policy',\"default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self' 'unsafe-inline'; connect-src 'self'; img-src 'self' data:; object-src 'none'; base-uri 'none'; frame-ancestors 'none'\"); self.end_headers(); self.wfile.write(data)
  elif path=='/api/status': self.send_json(200,status())
  else: self.send_json(404,{'error':'not_found'})
 def do_POST(self):
  if self.headers.get('Origin')!='http://127.0.0.1:8765': self.send_json(403,{'error':'origin_rejected'}); return
  if self.headers.get('Content-Type','').split(';')[0]!='application/json': self.send_json(415,{'error':'json_required'}); return
  try:
   n=int(self.headers.get('Content-Length','0'))
   if n<1 or n>1024: raise ValueError('invalid_body_size')
   key=json.loads(self.rfile.read(n)).get('app')
   if key not in APPS: self.send_json(400,{'error':'app_not_allowed'}); return
   subprocess.Popen(APPS[key],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,start_new_session=True); audit('launch_app',key); self.send_json(200,{'ok':True,'launched':key})
  except Exception as exc: self.send_json(400,{'error':str(exc)[:160]})
 def log_message(self, fmt, *args): pass
if __name__=='__main__': ThreadingHTTPServer((HOST,PORT),Handler).serve_forever()
