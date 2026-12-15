#!/usr/bin/env python3
"""
Chat con Nemotron (AnalogHM): una pagina local para conversar con Nemotron 3 Ultra.

- Usa la clave que ya guardo el Plugin Builder en esta PC. La clave se queda en el programa:
  nunca se manda a la pagina, al navegador ni al telefono.
- Normal: solo se abre en esta PC (http://127.0.0.1:8765).
- Con --wifi: tambien desde el telefono en la misma red de la casa, con un codigo de acceso.
  Solo acepta equipos de la red local (direcciones privadas). No abre nada hacia internet.

Uso:  py builder\\chat_nemotron.py          (solo esta PC)
      py builder\\chat_nemotron.py --wifi   (esta PC y el telefono en el wifi de la casa)
"""
import argparse
import http.server
import ipaddress
import json
import os
import secrets
import socket
import sys
import threading
import urllib.error
import urllib.parse
import urllib.request
import webbrowser

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analoghm_builder as builder  # noqa: E402  (reutiliza la clave guardada y los proveedores)

PUERTO = 8765
SISTEMA = (
    "Eres Nemotron, el asistente de AnalogHM, una marca de plugins de audio. Hablas con Juan, productor musical. "
    "Responde en espanol, claro y amable, con parrafos cortos. Usa **negritas** para lo importante y listas cuando ayuden. "
    "Si escribes codigo, ponlo en bloques ``` con el lenguaje. Si no sabes algo, dilo."
)



def contexto_del_builder():
    """Reglas, metodo, el ejemplo revisado de Top Mesa y las lecciones aprendidas: lo que Nemotron sabe de AnalogHM."""
    aqui = os.path.dirname(os.path.abspath(__file__))
    partes = []
    for titulo, rel in (("Reglas de AnalogHM", "reglas.md"), ("Metodo de trabajo", "metodo.md"),
                        ("Ejemplo revisado: TopMesaProcessor.h", "ejemplos/TopMesa/TopMesaProcessor.h"),
                        ("Ejemplo revisado: TopMesaProcessor.cpp", "ejemplos/TopMesa/TopMesaProcessor.cpp")):
        ruta = os.path.join(aqui, *rel.split("/"))
        if os.path.exists(ruta):
            with open(ruta, encoding="utf-8", errors="replace") as f:
                partes.append("## %s\n%s" % (titulo, f.read()))
    lecciones = builder.leer_lecciones(os.path.dirname(aqui))
    if lecciones:
        partes.append("## Lecciones que aprendiste tu solo arreglando tus errores\n" + "\n".join(lecciones))
    if not partes:
        return ""
    return ("\n\nContexto del Plugin Builder (es lo que sigues cuando programas plugins para AnalogHM; "
            "usalo cuando Juan te pregunte de plugins, no lo recites):\n\n" + "\n\n".join(partes))


CFG, CLAVE = None, None
CONTEXTO = ""
CODIGO = None          # codigo de acceso para el modo wifi
SOLO_LOCAL = True


def red_privada(ip):
    try:
        d = ipaddress.ip_address(ip.split("%")[0])
    except ValueError:
        return False
    if d.version == 6 and d.ipv4_mapped:
        d = d.ipv4_mapped
    return d.is_loopback or (d.is_private and not d.is_global) or d.is_link_local


def ip_de_la_casa():
    """La direccion de esta PC en el wifi (no manda nada a internet: solo elige la interfaz)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("192.168.0.1", 9))
        return s.getsockname()[0]
    except OSError:
        return None
    finally:
        s.close()


def hablar_con_nemotron(mensajes, enviar):
    """Llama a la API con streaming y va mandando a la pagina cada trozo de texto."""
    p = builder.PROVEEDORES[CFG.get("proveedor", "nvidia")]
    url = os.environ.get("ANALOGHM_BUILDER_URL") or CFG.get("url") or p["url"]
    cuerpo = {
        "model": CFG.get("modelo") or p["modelo"],
        "messages": [{"role": "system", "content": SISTEMA + CONTEXTO}] + mensajes,
        "temperature": 0.6,
        "top_p": 0.95,
        "max_tokens": 8192,
        "stream": True,
    }
    if CFG.get("proveedor", "nvidia") == "nvidia":
        cuerpo["chat_template_kwargs"] = {"enable_thinking": bool(CFG.get("pensar", True))}
    req = urllib.request.Request(url, data=json.dumps(cuerpo).encode("utf-8"), method="POST", headers={
        "Authorization": "Bearer " + CLAVE,
        "Content-Type": "application/json",
        "Accept": "text/event-stream",
        "User-Agent": "AnalogHM-Chat/" + builder.VERSION,
    })
    try:
        resp = urllib.request.urlopen(req, timeout=600)
    except urllib.error.HTTPError as e:
        detalle = e.read().decode("utf-8", "replace")[:300]
        if e.code in (401, 403):
            enviar({"error": "NVIDIA rechazo la clave (%s). Cambiala con: py builder\\analoghm_builder.py --clave" % e.code})
        elif e.code == 429:
            enviar({"error": "Demasiados mensajes seguidos (limite de la API gratis). Espera un minuto y vuelve a intentar."})
        else:
            enviar({"error": "La API respondio %s: %s" % (e.code, detalle)})
        return
    except (urllib.error.URLError, OSError) as e:
        enviar({"error": "No pude conectar con NVIDIA: %s" % getattr(e, "reason", e)})
        return
    pensando = False
    with resp:
        for crudo in resp:
            linea = crudo.decode("utf-8", "replace").strip()
            if not linea.startswith("data:"):
                continue
            dato = linea[5:].strip()
            if dato == "[DONE]":
                break
            try:
                obj = json.loads(dato)
            except ValueError:
                continue
            if obj.get("error"):
                enviar({"error": str(obj["error"].get("message", obj["error"]))})
                return
            for ch in obj.get("choices") or []:
                d = ch.get("delta") or {}
                if (d.get("reasoning_content") or d.get("reasoning")) and not pensando:
                    pensando = True
                    enviar({"estado": "pensando"})
                if d.get("content"):
                    enviar({"t": d["content"]})
    enviar({"fin": True})


class Manejador(http.server.BaseHTTPRequestHandler):
    server_version = "AnalogHMChat"

    def log_message(self, *args):
        pass  # sin ruido en la consola

    # --- seguridad: solo la red de la casa, con el nombre de host esperado y el codigo en modo wifi ---
    def permitido(self):
        ip = self.client_address[0]
        if SOLO_LOCAL and not ipaddress.ip_address(ip.split("%")[0]).is_loopback:
            return False
        if not red_privada(ip):
            return False
        host = (self.headers.get("Host") or "").rsplit(":", 1)[0].strip("[]")
        if host not in ("127.0.0.1", "localhost", self.server.server_address[0]):
            return False  # evita que una pagina de internet use el chat por "DNS rebinding"
        origen = self.headers.get("Origin")
        if origen and urllib.parse.urlparse(origen).hostname not in ("127.0.0.1", "localhost", self.server.server_address[0]):
            return False
        if CODIGO and not ipaddress.ip_address(ip.split("%")[0]).is_loopback:
            galleta = self.headers.get("Cookie") or ""
            if ("acceso=" + CODIGO) not in galleta.replace(" ", "").split(";"):
                return "codigo"
        return True

    def responder(self, codigo, tipo, cuerpo, extra=None):
        datos = cuerpo.encode("utf-8")
        self.send_response(codigo)
        self.send_header("Content-Type", tipo)
        self.send_header("Content-Length", str(len(datos)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Frame-Options", "DENY")
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(datos)

    def do_GET(self):
        ruta = urllib.parse.urlparse(self.path)
        ok = self.permitido()
        if ok is False:
            return self.responder(403, "text/plain; charset=utf-8", "No permitido.")
        if ok == "codigo":
            pedido = urllib.parse.parse_qs(ruta.query).get("codigo", [""])[0].strip().upper()
            if pedido and secrets.compare_digest(pedido, CODIGO):
                return self.responder(303, "text/plain", "", {
                    "Location": "/",
                    "Set-Cookie": "acceso=%s; Path=/; HttpOnly; SameSite=Strict; Max-Age=2592000" % CODIGO})
            return self.responder(200, "text/html; charset=utf-8", PAGINA_CODIGO)
        if ruta.path == "/":
            return self.responder(200, "text/html; charset=utf-8", PAGINA)
        self.responder(404, "text/plain; charset=utf-8", "No existe.")

    def do_POST(self):
        if self.permitido() is not True:
            return self.responder(403, "text/plain; charset=utf-8", "No permitido.")
        if urllib.parse.urlparse(self.path).path != "/api/chat":
            return self.responder(404, "text/plain; charset=utf-8", "No existe.")
        try:
            largo = int(self.headers.get("Content-Length") or 0)
            if largo > 2_000_000:
                raise ValueError("demasiado largo")
            pedido = json.loads(self.rfile.read(largo).decode("utf-8"))
            mensajes = [{"role": m["role"], "content": str(m["content"])}
                        for m in pedido.get("mensajes", []) if m.get("role") in ("user", "assistant")][-40:]
        except Exception:
            return self.responder(400, "text/plain; charset=utf-8", "Pedido no valido.")
        self.send_response(200)
        self.send_header("Content-Type", "application/x-ndjson; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.end_headers()

        def enviar(obj):
            try:
                self.wfile.write((json.dumps(obj, ensure_ascii=False) + "\n").encode("utf-8"))
                self.wfile.flush()
            except OSError:
                raise ConnectionAbortedError  # la pagina se cerro: deja de leer la respuesta
        try:
            hablar_con_nemotron(mensajes, enviar)
        except ConnectionAbortedError:
            pass


def main():
    global CFG, CLAVE, CODIGO, SOLO_LOCAL, CONTEXTO
    ap = argparse.ArgumentParser(description="Chat con Nemotron (AnalogHM)")
    ap.add_argument("--wifi", action="store_true", help="permite abrirlo desde el telefono en el wifi de la casa")
    ap.add_argument("--puerto", type=int, default=PUERTO)
    ap.add_argument("--sin-abrir", action="store_true", help="no abre el navegador solo")
    args = ap.parse_args()
    try:
        sys.stdout.reconfigure(encoding="utf-8")
    except Exception:
        pass

    CFG, CLAVE = builder.cargar_config()
    if not CLAVE:
        print("No hay una clave guardada. Abre primero el Plugin Builder para guardarla:")
        print("    py builder\\analoghm_builder.py --clave")
        return 1

    CONTEXTO = contexto_del_builder()
    direccion = "127.0.0.1"
    if args.wifi:
        ip = ip_de_la_casa()
        if not ip or not red_privada(ip) or ipaddress.ip_address(ip).is_loopback:
            print("No encontre una red wifi de la casa (direccion privada). Abro solo en esta PC.")
        else:
            direccion, SOLO_LOCAL = ip, False
            CODIGO = "".join(secrets.choice("ABCDEFGHJKLMNPQRSTUVWXYZ23456789") for _ in range(6))

    servidor = http.server.ThreadingHTTPServer((direccion, args.puerto), Manejador)
    servidor.daemon_threads = True
    local = "http://%s:%d/" % (direccion, args.puerto)
    print("Chat con Nemotron (AnalogHM)\n")
    print("En esta PC:      " + local)
    if not SOLO_LOCAL:
        print("En el telefono:  " + local + "   (conectado al mismo wifi de la casa)")
        print("Codigo de acceso: " + CODIGO + "   (te lo pide la primera vez en el telefono)")
        print("\nSi Windows pregunta por el Firewall, marca SOLO 'Redes privadas'.")
    print("\nDeja esta ventana abierta mientras usas el chat. Para cerrarlo: Ctrl+C o cierra la ventana.")
    abrir = local if SOLO_LOCAL else local + "?codigo=" + CODIGO
    if not args.sin_abrir:
        threading.Timer(0.8, lambda: webbrowser.open(abrir)).start()
    try:
        servidor.serve_forever()
    except KeyboardInterrupt:
        print("\nChat cerrado.")
    return 0


PAGINA_CODIGO = """<!DOCTYPE html><html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>Nemotron - AnalogHM</title>
<style>body{margin:0;background:#000;color:#fff;font:18px -apple-system,system-ui,sans-serif;display:flex;min-height:100vh;align-items:center;justify-content:center}
form{display:flex;flex-direction:column;gap:16px;width:min(320px,86vw);text-align:center}
input{font-size:24px;letter-spacing:6px;text-align:center;text-transform:uppercase;background:#1c1c1e;color:#fff;border:1px solid #3a3a3c;border-radius:22px;padding:14px}
button{font-size:18px;background:#8a4a3a;color:#fff;border:0;border-radius:22px;padding:14px}</style></head>
<body><form method="get" action="/"><div>Escribe el codigo de acceso que aparece en la ventana del chat en tu PC.</div>
<input name="codigo" maxlength="6" autocomplete="off" autofocus><button>Entrar</button></form></body></html>"""

PAGINA = r"""<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover, interactive-widget=resizes-content">
<meta name="theme-color" content="#000000">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>Nemotron - AnalogHM</title>
<style>
  :root { --fondo:#000; --ia:#262628; --yo:#8a4a3a; --barra:#1c1c1e; --borde:#3a3a3c; --gris:#8e8e93; }
  * { box-sizing: border-box; }
  html, body { margin:0; height:100%; background:var(--fondo); color:#fff;
    font-family:-apple-system, BlinkMacSystemFont, "SF Pro Text", "Segoe UI", system-ui, sans-serif; }
  body { display:flex; flex-direction:column; height:100dvh; }
  header { flex:none; display:flex; align-items:center; justify-content:center; position:relative;
    padding:calc(10px + env(safe-area-inset-top)) 16px 10px; }
  .logo { width:44px; height:44px; border-radius:50%; background:radial-gradient(circle at 35% 30%, #a65a46, #5a2c22);
    display:flex; align-items:center; justify-content:center; box-shadow:0 0 0 1px #ffffff1f; }
  .logo svg { width:24px; height:24px; }
  .nuevo { position:absolute; right:14px; top:calc(16px + env(safe-area-inset-top)); background:none; border:0;
    color:var(--gris); font-size:15px; padding:8px; cursor:pointer; }
  #chat { flex:1; overflow-y:auto; padding:8px 14px 16px; display:flex; flex-direction:column; gap:12px;
    -webkit-overflow-scrolling:touch; }
  .vacio { margin:auto; text-align:center; color:var(--gris); font-size:17px; line-height:1.5; max-width:300px; }
  .msg { max-width:min(82%, 720px); padding:12px 17px; border-radius:22px; font-size:18px; line-height:1.45;
    overflow-wrap:anywhere; }
  .ia { align-self:flex-start; background:var(--ia); border-bottom-left-radius:8px; }
  .yo { align-self:flex-end; background:var(--yo); border-bottom-right-radius:8px; white-space:pre-wrap; }
  .msg p { margin:0 0 10px; } .msg p:last-child { margin-bottom:0; }
  .msg ul, .msg ol { margin:0 0 10px; padding-left:24px; } .msg li { margin:3px 0; }
  .msg h3 { font-size:19px; margin:4px 0 8px; }
  .msg code { font-family:ui-monospace, Menlo, Consolas, monospace; font-size:15px; background:#ffffff1a;
    padding:1px 5px; border-radius:6px; }
  .msg pre { background:#111; border:1px solid var(--borde); border-radius:12px; padding:10px 12px; overflow-x:auto;
    margin:0 0 10px; } .msg pre code { background:none; padding:0; font-size:14px; white-space:pre; }
  .error { align-self:center; background:#3a1414; color:#ffb4a8; font-size:16px; border-radius:16px; }
  .puntos { display:inline-flex; gap:5px; align-items:center; color:var(--gris); font-size:16px; }
  .puntos i { width:8px; height:8px; border-radius:50%; background:var(--gris); animation:salto 1.2s infinite; }
  .puntos i:nth-child(2){animation-delay:.15s} .puntos i:nth-child(3){animation-delay:.3s}
  @keyframes salto { 0%,60%,100%{opacity:.3; transform:none} 30%{opacity:1; transform:translateY(-3px)} }
  footer { flex:none; padding:8px 12px calc(10px + env(safe-area-inset-bottom)); }
  .barra { display:flex; align-items:flex-end; gap:8px; background:var(--barra); border:1px solid var(--borde);
    border-radius:26px; padding:6px 6px 6px 18px; }
  textarea { flex:1; resize:none; border:0; outline:0; background:none; color:#fff; font:inherit; font-size:18px;
    line-height:1.4; max-height:160px; padding:8px 0; }
  textarea::placeholder { color:var(--gris); }
  #enviar { flex:none; width:40px; height:40px; border-radius:50%; border:0; background:#fff; color:#000;
    display:flex; align-items:center; justify-content:center; cursor:pointer; }
  #enviar:disabled { background:#48484a; color:#1c1c1e; cursor:default; }
  #enviar svg { width:20px; height:20px; }
</style>
</head>
<body>
<header>
  <div class="logo" title="AnalogHM">
    <svg viewBox="0 0 24 24" fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round" aria-hidden="true">
      <path d="M3 12h3l2-6 3 12 3-9 2 3h5"/></svg>
  </div>
  <button class="nuevo" id="nuevo" title="Empezar una conversacion nueva">Nuevo</button>
</header>
<main id="chat"></main>
<footer>
  <div class="barra">
    <textarea id="texto" rows="1" placeholder="Mensaje" autocomplete="off"></textarea>
    <button id="enviar" disabled aria-label="Enviar">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">
        <path d="M12 19V5M5 12l7-7 7 7"/></svg>
    </button>
  </div>
</footer>
<script>
const chat = document.getElementById("chat"), texto = document.getElementById("texto"), boton = document.getElementById("enviar");
let historia = JSON.parse(localStorage.getItem("nemotron-chat") || "[]");
let ocupado = false;

function escapar(s) { return s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;"); }
function enLinea(s) {
  return s.replace(/`([^`\n]+)`/g, "<code>$1</code>")
          .replace(/\*\*([^*\n][^*]*?)\*\*/g, "<strong>$1</strong>")
          .replace(/(^|[^*])\*([^*\n]+)\*(?!\*)/g, "$1<em>$2</em>");
}
// Markdown sencillo, linea por linea: parrafos, negritas, cursivas, listas, titulos y bloques de codigo
function formato(md) {
  const partes = md.split(/```/), html = [];
  partes.forEach((parte, i) => {
    if (i % 2 === 1) {
      const codigo = parte.replace(/^[^\n]*\n/, "");
      html.push("<pre><code>" + escapar(codigo.replace(/\n$/, "")) + "</code></pre>");
      return;
    }
    let parrafo = [], lista = null;
    const cerrarParrafo = () => { if (parrafo.length) html.push("<p>" + parrafo.join("<br>") + "</p>"); parrafo = []; };
    const cerrarLista = () => { if (lista) html.push("<" + lista.tipo + ">" + lista.items.join("") + "</" + lista.tipo + ">"); lista = null; };
    escapar(parte).split("\n").forEach(linea => {
      const vineta = linea.match(/^\s*[-*•]\s+(.*)$/), numero = linea.match(/^\s*\d+[.)]\s+(.*)$/);
      if (!linea.trim()) { cerrarParrafo(); cerrarLista(); }
      else if (vineta || numero) {
        cerrarParrafo();
        const tipo = vineta ? "ul" : "ol";
        if (lista && lista.tipo !== tipo) cerrarLista();
        if (!lista) lista = { tipo, items: [] };
        lista.items.push("<li>" + enLinea((vineta || numero)[1]) + "</li>");
      }
      else if (/^#{1,4}\s/.test(linea)) { cerrarParrafo(); cerrarLista(); html.push("<h3>" + enLinea(linea.replace(/^#+\s*/, "")) + "</h3>"); }
      else { cerrarLista(); parrafo.push(enLinea(linea)); }
    });
    cerrarParrafo(); cerrarLista();
  });
  return html.join("");
}
function burbuja(rol, contenido) {
  const d = document.createElement("div");
  d.className = "msg " + (rol === "user" ? "yo" : rol === "error" ? "error" : "ia");
  if (rol === "user" || rol === "error") d.textContent = contenido; else d.innerHTML = formato(contenido);
  chat.appendChild(d);
  return d;
}
function abajo() { chat.scrollTop = chat.scrollHeight; }
function pintar() {
  chat.innerHTML = "";
  if (!historia.length) {
    const v = document.createElement("div");
    v.className = "vacio";
    v.innerHTML = "Hola, Juan.<br>Escribele a Nemotron lo que quieras.";
    chat.appendChild(v);
  }
  historia.forEach(m => burbuja(m.role, m.content));
  abajo();
}
function guardar() { localStorage.setItem("nemotron-chat", JSON.stringify(historia.slice(-60))); }
function ajustar() {
  texto.style.height = "auto";
  texto.style.height = Math.min(texto.scrollHeight, 160) + "px";
  boton.disabled = ocupado || !texto.value.trim();
}

async function mandar() {
  const pregunta = texto.value.trim();
  if (!pregunta || ocupado) return;
  if (!historia.length) chat.innerHTML = "";
  ocupado = true; texto.value = ""; ajustar();
  historia.push({ role: "user", content: pregunta }); guardar();
  burbuja("user", pregunta);
  const ia = burbuja("assistant", "");
  ia.innerHTML = '<span class="puntos"><i></i><i></i><i></i></span>';
  abajo();
  let respuesta = "", error = null;
  try {
    const r = await fetch("/api/chat", { method: "POST", headers: { "Content-Type": "application/json" },
                                         body: JSON.stringify({ mensajes: historia }) });
    if (!r.ok) throw new Error(r.status === 403 ? "Acceso no permitido. Vuelve a abrir el enlace con el codigo." : "Error " + r.status);
    const lector = r.body.getReader(), dec = new TextDecoder();
    let resto = "";
    while (true) {
      const { value, done } = await lector.read();
      if (done) break;
      resto += dec.decode(value, { stream: true });
      const lineas = resto.split("\n"); resto = lineas.pop();
      for (const l of lineas) {
        if (!l.trim()) continue;
        const o = JSON.parse(l);
        if (o.error) error = o.error;
        if (o.estado === "pensando" && !respuesta)
          ia.innerHTML = '<span class="puntos"><i></i><i></i><i></i>&nbsp;Pensando</span>';
        if (o.t) {
          const cerca = chat.scrollHeight - chat.scrollTop - chat.clientHeight < 80;
          respuesta += o.t; ia.innerHTML = formato(respuesta);
          if (cerca) abajo();
        }
      }
    }
  } catch (e) { error = e.message || String(e); }
  if (respuesta) { historia.push({ role: "assistant", content: respuesta }); guardar(); }
  else ia.remove();
  if (error) burbuja("error", error);
  ocupado = false; ajustar(); abajo();
}

texto.addEventListener("input", ajustar);
texto.addEventListener("keydown", e => {
  // En la PC: Enter envia y Shift+Enter hace un salto de linea. En el telefono, Enter es salto de linea.
  if (e.key === "Enter" && !e.shiftKey && !("ontouchstart" in window)) { e.preventDefault(); mandar(); }
});
boton.addEventListener("click", mandar);
document.getElementById("nuevo").addEventListener("click", () => {
  if (ocupado) return;
  if (historia.length && !confirm("Empezar una conversacion nueva?")) return;
  historia = []; guardar(); pintar(); texto.focus();
});
pintar(); ajustar();
</script>
</body>
</html>
"""

if __name__ == "__main__":
    raise SystemExit(main())
