#!/usr/bin/python3
"""NEBULA ANNA photo-to-hologram service. Local-only; source photos are not stored."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse, parse_qs
import base64, json, os, re, time, uuid, urllib.request, urllib.error

HOST, PORT = "127.0.0.1", 8765
ROOT = Path.home()
WEB = Path("/usr/share/nebula-anna")
OUTPUT = ROOT / ".local/share/nebula-anna/avatars"
KEY_FILE = ROOT / ".config/nebula-anna/api-key"
MAX_IMAGE = 15 * 1024 * 1024
STYLES = {
 "V1": "a refined black futuristic full-body technical suit, modest high collar, subtle cyan illuminated seams, fitted but practical design, black boots",
 "V2": "an elegant floor-length black evening gown with tasteful silver detailing, formal and refined",
 "V3": "a modern casual black outfit with a subtle cyan accent, tasteful and practical, contemporary style"
}
ALLOWED = {"image/jpeg":"jpg", "image/png":"png", "image/webp":"webp"}

def get_key():
    key = os.environ.get("OPENAI_API_KEY", "").strip()
    if key:
        return key
    try:
        return KEY_FILE.read_text(encoding="utf-8").strip()
    except OSError:
        return ""

def send_json(handler, code, payload):
    data = json.dumps(payload, ensure_ascii=False).encode("utf-8")
    handler.send_response(code)
    handler.send_header("Content-Type", "application/json; charset=utf-8")
    handler.send_header("Content-Length", str(len(data)))
    handler.send_header("Cache-Control", "no-store")
    handler.send_header("X-Content-Type-Options", "nosniff")
    handler.end_headers()
    handler.wfile.write(data)

def make_edit(image_bytes, content_type, style):
    key = get_key()
    if not key:
        raise RuntimeError("Chýba OpenAI API kľúč. Nastav ho v ~/.config/nebula-anna/api-key.")
    boundary = "----NEBULAANNA" + uuid.uuid4().hex
    prompt = (
      "Edit the supplied photograph into a photorealistic full-body blue holographic AI assistant portrait. "
      "CRITICAL IDENTITY PRESERVATION: preserve the exact same woman's identity and recognizable face from the input. "
      "Do not redesign, beautify, stylize, shorten, widen, narrow or otherwise alter her face. Preserve her original "
      "face length, oval proportions, forehead, cheek shape, jawline, chin, eyes, eyebrows, nose, lips, expression, "
      "skin tone and distinctive facial details. Preserve her original hairstyle and hair colour as closely as possible. "
      "Change only the clothing to: " + STYLES[style] + ". "
      "Show a neutral upright standing pose, full body, hands relaxed naturally at her sides. "
      "Add a restrained translucent cyan-blue holographic glow, fine scan lines and subtle luminous edge lighting. "
      "Keep the face realistic and naturally coloured; do not put strong holographic distortion over facial features. "
      "Dark clean futuristic background, premium realistic science-fiction projection. No text, no logos, no extra people."
    )
    fields = [
      ("model", "gpt-image-2.5-sunburst"),
      ("prompt", prompt),
      ("size", "1024x1536"),
      ("quality", "high"),
      ("output_format", "png")
    ]
    chunks = []
    for name, value in fields:
      chunks.append((f"--{boundary}\r\nContent-Disposition: form-data; name=\"{name}\"\r\n\r\n{value}\r\n").encode())
    ext = ALLOWED[content_type]
    chunks.append((f"--{boundary}\r\nContent-Disposition: form-data; name=\"image\"; filename=\"reference.{ext}\"\r\nContent-Type: {content_type}\r\n\r\n").encode() + image_bytes + b"\r\n")
    chunks.append(f"--{boundary}--\r\n".encode())
    body = b"".join(chunks)
    request = urllib.request.Request(
      "https://api.openai.com/v1/images/edits", data=body, method="POST",
      headers={"Authorization":"Bearer "+key, "Content-Type":"multipart/form-data; boundary="+boundary}
    )
    try:
      with urllib.request.urlopen(request, timeout=240) as response:
        payload = json.loads(response.read())
    except urllib.error.HTTPError as exc:
      detail = exc.read(2000).decode("utf-8", "replace")
      raise RuntimeError("Generovanie zlyhalo (HTTP " + str(exc.code) + "): " + detail[:500])
    data = payload.get("data") or []
    if not data or not data[0].get("b64_json"):
      raise RuntimeError("Generátor nevrátil obrázok.")
    return base64.b64decode(data[0]["b64_json"])

class Handler(BaseHTTPRequestHandler):
    server_version = "NEBULA-ANNA/0.2"
    def do_GET(self):
      path = urlparse(self.path).path
      if path == "/":
        data = (WEB / "index.html").read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Content-Security-Policy", "default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self' 'unsafe-inline'; img-src 'self' blob:; connect-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'")
        self.end_headers()
        self.wfile.write(data)
      elif path == "/api/status":
        send_json(self, 200, {"assistant":"ANNA","status":"ready","api_key_configured":bool(get_key()),"styles":list(STYLES.keys()),"source_photo_storage":"disabled"})
      elif path.startswith("/generated/"):
        name = path.rsplit("/",1)[-1]
        if not re.fullmatch(r"[a-f0-9]{32}\.png", name):
          send_json(self, 404, {"error":"not_found"}); return
        file = OUTPUT / name
        if not file.is_file():
          send_json(self, 404, {"error":"not_found"}); return
        data = file.read_bytes()
        self.send_response(200); self.send_header("Content-Type","image/png")
        self.send_header("Content-Length",str(len(data))); self.send_header("Cache-Control","private, max-age=3600")
        self.end_headers(); self.wfile.write(data)
      else:
        send_json(self, 404, {"error":"not_found"})
    def do_POST(self):
      parsed = urlparse(self.path)
      if parsed.path != "/api/generate":
        send_json(self,404,{"error":"not_found"}); return
      if self.headers.get("Origin") != f"http://127.0.0.1:{PORT}":
        send_json(self,403,{"error":"origin_rejected"}); return
      style = parse_qs(parsed.query).get("style",[""])[0]
      if style not in STYLES:
        send_json(self,400,{"error":"Vyber verziu Anny."}); return
      content_type = self.headers.get("Content-Type","").split(";")[0].lower()
      if content_type not in ALLOWED:
        send_json(self,415,{"error":"Použi fotografiu JPG, PNG alebo WebP."}); return
      try:
        length = int(self.headers.get("Content-Length","0"))
      except ValueError:
        length = 0
      if length < 1 or length > MAX_IMAGE:
        send_json(self,413,{"error":"Fotografia musí mať najviac 15 MB."}); return
      source = self.rfile.read(length)
      if len(source) != length:
        send_json(self,400,{"error":"Neúplný súbor."}); return
      try:
        result = make_edit(source, content_type, style)
        OUTPUT.mkdir(parents=True, exist_ok=True)
        name = uuid.uuid4().hex + ".png"
        (OUTPUT / name).write_bytes(result)
        # Keep the latest 12 generated portraits; source uploads are never written to disk.
        old = sorted(OUTPUT.glob("*.png"), key=lambda p:p.stat().st_mtime, reverse=True)
        for item in old[12:]:
          try: item.unlink()
          except OSError: pass
        send_json(self,200,{"ok":True,"style":style,"image":"/generated/"+name})
      except Exception as exc:
        send_json(self,500,{"error":str(exc)[:700]})
    def log_message(self, fmt, *args):
      return

if __name__ == "__main__":
    ThreadingHTTPServer((HOST, PORT), Handler).serve_forever()
