#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
AnalogHM Plugin Builder
-----------------------
Claude escribe el plan de un plugin (builder/planes/<Plugin>/plan.md) en una rama
"nemotron/<Plugin>" de GitHub. Este programa, en tu PC:
  1. baja esa rama,
  2. le pasa cada paso pendiente a Nemotron 3 Ultra (la IA gratis de NVIDIA) con TU clave,
  3. guarda los archivos que Nemotron escribe (solo los que el paso permite),
  4. hace un commit por paso y lo sube a GitHub, donde se compila solo.

Tu clave de API se guarda cifrada con tu usuario de Windows en
%APPDATA%\\AnalogHM\\PluginBuilder y nunca entra al repositorio.

Uso (doble clic en "Ejecutar Builder.cmd", o desde una terminal):
  py builder\\analoghm_builder.py                 -> te muestra los planes y eliges uno
  py builder\\analoghm_builder.py --plan TopTrim  -> corre los pasos pendientes de ese plan
  py builder\\analoghm_builder.py --plan TopTrim --repetir 2   -> vuelve a hacer el paso 2
  py builder\\analoghm_builder.py --clave         -> cambia tu clave o el proveedor
  py builder\\analoghm_builder.py --sin-subir     -> hace todo pero no sube a GitHub
  py builder\\analoghm_builder.py --plan TopTrim --arreglar   -> espera la compilacion y, si falla, Nemotron se corrige solo
  py builder\\analoghm_builder.py --intentos 0    -> no intenta corregirse solo

Se corrige solo (1.3): despues de subir, espera la compilacion de GitHub. Si falla, le pasa a Nemotron los
errores del compilador y de las pruebas (los junta el flujo "Nemotron (Plugin Builder)" en avisos que se leen
sin clave) y reintenta hasta 3 veces. Cuando un arreglo funciona, Nemotron escribe la leccion en
builder/lecciones.md (y en tu PC) para no repetir ese error en los proximos plugins.
Solo usa la biblioteca estandar de Python 3.9+ y git.
"""

import argparse
import base64
import getpass
import json
import os
import posixpath
import re
import subprocess
import sys
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request

VERSION = "1.3"

PROVEEDORES = {
    "nvidia": {
        "nombre": "NVIDIA (build.nvidia.com)",
        "url": "https://integrate.api.nvidia.com/v1/chat/completions",
        "modelo": "nvidia/nemotron-3-ultra-550b-a55b",
        "prefijo": "nvapi-",
    },
    "openrouter": {
        "nombre": "OpenRouter (modelo :free)",
        "url": "https://openrouter.ai/api/v1/chat/completions",
        "modelo": "nvidia/nemotron-3-ultra-550b-a55b:free",
        "prefijo": "sk-or-",
    },
}

RAMA_PREFIJO = "nemotron/"
CARPETA_PLANES = "builder/planes"
NOMBRE_FLUJO = "Nemotron (Plugin Builder)"     # el flujo de GitHub que compila los planes
JOB_ERRORES = "Errores para Nemotron"          # el trabajo de ese flujo que junta los errores
LECCIONES = "builder/lecciones.md"
MAX_LECCIONES = 80


# ---------------------------------------------------------------------------
# Mensajes en consola
# ---------------------------------------------------------------------------
def info(msg=""):
    print(msg, flush=True)


def aviso(msg):
    print("  ! " + msg, flush=True)


def fallo(msg, codigo=1):
    print("\nERROR: " + msg, flush=True)
    raise SystemExit(codigo)


# ---------------------------------------------------------------------------
# Clave guardada solo en esta PC
# ---------------------------------------------------------------------------
def carpeta_config():
    propia = os.environ.get("ANALOGHM_BUILDER_CONFIG")  # solo para pruebas
    if propia:
        return propia
    if os.name == "nt":
        base = os.environ.get("APPDATA") or os.path.expanduser("~")
    else:
        base = os.path.join(os.path.expanduser("~"), ".config")
    return os.path.join(base, "AnalogHM", "PluginBuilder")


def _dpapi(datos, cifrar):
    """Cifra o descifra con DPAPI de Windows (solo tu usuario de Windows puede leerlo)."""
    import ctypes
    from ctypes import wintypes

    class BLOB(ctypes.Structure):
        _fields_ = [("cbData", wintypes.DWORD), ("pbData", ctypes.POINTER(ctypes.c_char))]

    buf = ctypes.create_string_buffer(datos, len(datos))
    entrada = BLOB(len(datos), ctypes.cast(buf, ctypes.POINTER(ctypes.c_char)))
    salida = BLOB()
    crypt32 = ctypes.windll.crypt32
    fn = crypt32.CryptProtectData if cifrar else crypt32.CryptUnprotectData
    ok = fn(ctypes.byref(entrada), None, None, None, None, 0, ctypes.byref(salida))
    if not ok:
        raise OSError("DPAPI no pudo " + ("cifrar" if cifrar else "descifrar") + " la clave")
    try:
        return ctypes.string_at(salida.pbData, salida.cbData)
    finally:
        ctypes.windll.kernel32.LocalFree(salida.pbData)


def guardar_config(cfg, clave):
    carpeta = carpeta_config()
    os.makedirs(carpeta, exist_ok=True)
    if os.name == "nt":
        cifrada = base64.b64encode(_dpapi(clave.encode("utf-8"), True)).decode("ascii")
        cfg = dict(cfg, clave_dpapi=cifrada)
        cfg.pop("clave_local", None)
    else:
        cfg = dict(cfg, clave_local=clave)  # fuera de Windows: archivo solo legible por ti
        cfg.pop("clave_dpapi", None)
    ruta = os.path.join(carpeta, "config.json")
    with open(ruta, "w", encoding="utf-8") as f:
        json.dump(cfg, f, indent=2)
    if os.name != "nt":
        os.chmod(ruta, 0o600)


def cargar_config():
    ruta = os.path.join(carpeta_config(), "config.json")
    if not os.path.exists(ruta):
        return None, None
    with open(ruta, encoding="utf-8") as f:
        cfg = json.load(f)
    clave = None
    try:
        if cfg.get("clave_dpapi") and os.name == "nt":
            clave = _dpapi(base64.b64decode(cfg["clave_dpapi"]), False).decode("utf-8")
        elif cfg.get("clave_local"):
            clave = cfg["clave_local"]
    except Exception:
        aviso("No pude leer tu clave guardada; te la voy a pedir otra vez.")
        clave = None
    return cfg, clave


def pedir_clave(cfg_anterior=None):
    info("\n=== Configurar la clave de Nemotron ===")
    info("La clave se guarda cifrada solo en esta PC. Nunca la pegues en un chat ni en GitHub.\n")
    info("  1) NVIDIA  - clave de build.nvidia.com (empieza con nvapi-)   [recomendado]")
    info("  2) OpenRouter - clave de openrouter.ai (empieza con sk-or-)")
    previo = (cfg_anterior or {}).get("proveedor", "nvidia")
    op = input("Elige 1 o 2 [%s]: " % ("1" if previo == "nvidia" else "2")).strip()
    proveedor = {"1": "nvidia", "2": "openrouter", "": previo}.get(op, "nvidia")
    p = PROVEEDORES[proveedor]
    for _ in range(3):
        clave = getpass.getpass("Pega tu clave de %s (no se ve al escribir) y pulsa Enter: " % p["nombre"]).strip()
        if not clave:
            continue
        if not clave.startswith(p["prefijo"]):
            aviso("Esa clave no empieza con %s. Revisa que sea la de %s." % (p["prefijo"], p["nombre"]))
            if input("Usarla igual? (s/n): ").strip().lower() != "s":
                continue
        cfg = dict(cfg_anterior or {})
        cfg.update({"proveedor": proveedor, "max_tokens": cfg.get("max_tokens", 32768)})
        guardar_config(cfg, clave)
        info("Clave guardada (%d caracteres, empieza con %s) en %s" % (len(clave), clave[:6], carpeta_config()))
        if proveedor == "nvidia" and len(clave) < 60:
            aviso("Las claves de NVIDIA suelen tener unos 70 caracteres. Puede que no se pegara completa.")
        return cfg, clave
    fallo("No se guardo ninguna clave.")


# ---------------------------------------------------------------------------
# Git
# ---------------------------------------------------------------------------
def git(*args, raiz=None, check=True, capturar=True):
    r = subprocess.run(["git"] + list(args), cwd=raiz, text=True, encoding="utf-8", errors="replace",
                       stdout=subprocess.PIPE if capturar else None,
                       stderr=subprocess.PIPE if capturar else None)
    if check and r.returncode != 0:
        fallo("git %s fallo:\n%s" % (" ".join(args), (r.stderr or r.stdout or "").strip()))
    return (r.stdout or "").strip() if capturar else ""


def raiz_repo():
    aqui = os.path.dirname(os.path.abspath(__file__))
    try:
        r = subprocess.run(["git", "rev-parse", "--show-toplevel"], cwd=aqui, text=True,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    except FileNotFoundError:
        fallo("No encuentro git. Instalalo con:  winget install --id Git.Git -e   y vuelve a abrir el programa.")
    if r.returncode != 0:
        fallo("Este programa tiene que estar dentro de tu copia del repositorio (git clone).")
    return r.stdout.strip()


def repo_github(raiz):
    url = git("remote", "get-url", "origin", raiz=raiz, check=False)
    m = re.search(r"github\.com[:/]+([^/]+)/([^/.]+?)(?:\.git)?/?$", url or "")
    return (m.group(1), m.group(2)) if m else (None, None)


def preparar_rama(raiz, plan):
    rama = RAMA_PREFIJO + plan
    cambios = git("status", "--porcelain", "--untracked-files=no", raiz=raiz)
    if cambios:
        fallo("Tienes cambios sin guardar en el repositorio:\n%s\nGuardalos o descartalos antes de seguir." % cambios)
    info("Bajando la rama %s de GitHub..." % rama)
    git("fetch", "origin", "+refs/heads/%s:refs/remotes/origin/%s" % (rama, rama), raiz=raiz)
    locales = git("branch", "--list", rama, raiz=raiz)
    if locales:
        git("checkout", rama, raiz=raiz)
        git("merge", "--ff-only", "origin/" + rama, raiz=raiz)
    else:
        git("checkout", "-b", rama, "origin/" + rama, raiz=raiz)
    if not git("config", "user.name", raiz=raiz, check=False):
        git("config", "user.name", "AnalogHM Builder", raiz=raiz)
    if not git("config", "user.email", raiz=raiz, check=False):
        git("config", "user.email", "builder@analoghm.local", raiz=raiz)
    return rama


def planes_remotos(raiz):
    salida = git("ls-remote", "--heads", "origin", "refs/heads/" + RAMA_PREFIJO + "*", raiz=raiz)
    prefijo = "refs/heads/" + RAMA_PREFIJO
    return sorted(l.split()[1][len(prefijo):] for l in salida.splitlines() if len(l.split()) == 2)


# ---------------------------------------------------------------------------
# Plan
# ---------------------------------------------------------------------------
class Paso:
    def __init__(self, numero, titulo):
        self.numero = numero
        self.titulo = titulo
        self.archivos = []
        self.leer = []
        self.texto = []


def ruta_segura(ruta):
    ruta = ruta.strip().strip("`").replace("\\", "/")
    limpia = posixpath.normpath(ruta)
    if not limpia or limpia.startswith("/") or limpia.startswith("..") or ":" in limpia or limpia.startswith(".git"):
        return None
    return limpia


def leer_plan(raiz, nombre):
    ruta = os.path.join(raiz, CARPETA_PLANES, nombre, "plan.md")
    if not os.path.exists(ruta):
        fallo("No encuentro %s/%s/plan.md en la rama." % (CARPETA_PLANES, nombre))
    with open(ruta, encoding="utf-8") as f:
        lineas = f.read().splitlines()
    general, pasos, actual = [], [], None
    for linea in lineas:
        m = re.match(r"^##\s+Paso\s+(\d+)\s*[:.\-]?\s*(.*)$", linea, re.I)
        if m:
            actual = Paso(int(m.group(1)), m.group(2).strip())
            pasos.append(actual)
            continue
        if actual is None:
            general.append(linea)
            continue
        m = re.match(r"^(archivos|leer)\s*:\s*(.*)$", linea.strip(), re.I)
        if m and not actual.texto:
            lista = [ruta_segura(x) for x in m.group(2).split(",") if x.strip()]
            if any(x is None for x in lista):
                fallo("El paso %d tiene una ruta no permitida: %s" % (actual.numero, m.group(2)))
            (actual.archivos if m.group(1).lower() == "archivos" else actual.leer).extend(lista)
            continue
        actual.texto.append(linea)
    if not pasos:
        fallo("El plan no tiene ningun '## Paso N: ...'.")
    for p in pasos:
        if not p.archivos:
            fallo("El paso %d no dice que archivos escribir (linea 'archivos: ...')." % p.numero)
    return "\n".join(general).strip(), pasos


def progreso(raiz, nombre):
    ruta = os.path.join(raiz, CARPETA_PLANES, nombre, "progreso.txt")
    if not os.path.exists(ruta):
        return set()
    with open(ruta, encoding="utf-8") as f:
        return {int(x) for x in re.findall(r"^\s*(\d+)", f.read(), re.M)}


def marcar_hecho(raiz, nombre, numero):
    hechos = progreso(raiz, nombre) | {numero}
    ruta = os.path.join(raiz, CARPETA_PLANES, nombre, "progreso.txt")
    with open(ruta, "w", encoding="utf-8", newline="\n") as f:
        f.write("# Pasos terminados por Nemotron (lo escribe el Builder)\n")
        for n in sorted(hechos):
            f.write("%d\n" % n)
    return posixpath.join(CARPETA_PLANES, nombre, "progreso.txt")


# ---------------------------------------------------------------------------
# Mensajes para Nemotron
# ---------------------------------------------------------------------------
def leer_archivo(raiz, rel, limite=120000):
    ruta = os.path.join(raiz, *rel.split("/"))
    if not os.path.exists(ruta):
        return None
    with open(ruta, encoding="utf-8", errors="replace") as f:
        txt = f.read()
    if len(txt) > limite:
        txt = txt[:limite] + "\n/* ... (cortado por largo) ... */\n"
    return txt


def cargar_reglas(raiz):
    """Reglas + metodo + las lecciones que Nemotron aprendio solo: el mensaje de sistema de cada llamada."""
    reglas = leer_archivo(raiz, "builder/reglas.md") or ""
    metodo = leer_archivo(raiz, "builder/metodo.md")
    if metodo:
        reglas = reglas.rstrip() + "\n\n" + metodo
    lecciones = leer_lecciones(raiz)
    if lecciones:
        reglas = (reglas.rstrip() + "\n\nLecciones que aprendiste tu solo arreglando tus propios errores en plugins anteriores "
                  "(ya te costaron una compilacion fallida; no los repitas):\n" + "\n".join(lecciones))
    return reglas


def armar_mensajes(raiz, general, paso):
    reglas = cargar_reglas(raiz)
    partes = ["# Proyecto\n" + general, "# Paso %d: %s\n" % (paso.numero, paso.titulo) + "\n".join(paso.texto).strip()]
    for rel in paso.leer:
        txt = leer_archivo(raiz, rel)
        if txt is None:
            aviso("El archivo de referencia %s no existe; sigo sin el." % rel)
            continue
        partes.append("# Archivo de referencia (solo leer): %s\n```\n%s\n```" % (rel, txt))
    for rel in paso.archivos:
        txt = leer_archivo(raiz, rel)
        if txt is not None:
            partes.append("# Version actual de %s (reescribelo completo con los cambios)\n```\n%s\n```" % (rel, txt))
    partes.append("# Archivos que debes entregar en este paso\n" + "\n".join("- " + a for a in paso.archivos) +
                  "\n\nEntrega cada archivo COMPLETO con este formato exacto, sin nada mas fuera de los bloques:\n"
                  "<<<ARCHIVO: ruta/del/archivo>>>\n(contenido completo)\n<<<FIN>>>")
    return [{"role": "system", "content": reglas}, {"role": "user", "content": "\n\n".join(partes)}]


# ---------------------------------------------------------------------------
# Llamada a la API (compatible con OpenAI, con streaming)
# ---------------------------------------------------------------------------
class ErrorApi(Exception):
    def __init__(self, codigo, texto):
        super().__init__("HTTP %s: %s" % (codigo, texto))
        self.codigo = codigo
        self.texto = texto


def _una_llamada(cfg, clave, mensajes, max_tokens):
    p = PROVEEDORES[cfg.get("proveedor", "nvidia")]
    url = os.environ.get("ANALOGHM_BUILDER_URL") or cfg.get("url") or p["url"]
    cuerpo = {
        "model": cfg.get("modelo") or p["modelo"],
        "messages": mensajes,
        "temperature": cfg.get("temperature", 0.6),
        "top_p": 0.95,
        "max_tokens": max_tokens,
        "stream": True,
    }
    if cfg.get("proveedor", "nvidia") == "nvidia":
        cuerpo["chat_template_kwargs"] = {"enable_thinking": bool(cfg.get("pensar", True))}
    encabezados = {
        "Authorization": "Bearer " + clave,
        "Content-Type": "application/json",
        "Accept": "text/event-stream",
        "User-Agent": "AnalogHM-Plugin-Builder/" + VERSION,
    }
    if cfg.get("proveedor") == "openrouter":
        encabezados["X-Title"] = "AnalogHM Plugin Builder"
    req = urllib.request.Request(url, data=json.dumps(cuerpo).encode("utf-8"), headers=encabezados, method="POST")
    try:
        resp = urllib.request.urlopen(req, timeout=600)
    except urllib.error.HTTPError as e:
        raise ErrorApi(e.code, e.read().decode("utf-8", "replace")[:800])
    except urllib.error.URLError as e:
        raise ErrorApi(0, str(e.reason))

    contenido, razonamiento, fin = [], 0, None
    ultimo_aviso = time.time()
    estado = ""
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
                raise ErrorApi(obj["error"].get("code", "?"), obj["error"].get("message", str(obj["error"])))
            for ch in obj.get("choices") or []:
                d = ch.get("delta") or {}
                r = d.get("reasoning_content") or d.get("reasoning")
                if r:
                    razonamiento += len(r)
                    if estado != "pensando":
                        estado = "pensando"
                        print("\n    Nemotron esta pensando", end="", flush=True)
                if d.get("content"):
                    contenido.append(d["content"])
                    if estado != "escribiendo":
                        estado = "escribiendo"
                        print("\n    Nemotron esta escribiendo", end="", flush=True)
                if ch.get("finish_reason"):
                    fin = ch["finish_reason"]
            if time.time() - ultimo_aviso > 3:
                print(".", end="", flush=True)
                ultimo_aviso = time.time()
    print("", flush=True)
    return "".join(contenido), fin


def llamar_nemotron(cfg, clave, mensajes):
    max_tokens = int(cfg.get("max_tokens", 32768))
    espera = 20
    for intento in range(1, 7):
        try:
            return _una_llamada(cfg, clave, mensajes, max_tokens)
        except ErrorApi as e:
            if e.codigo in (401, 403):
                if cfg.get("proveedor", "nvidia") == "nvidia":
                    fallo("NVIDIA rechazo la llamada (%s): %s\n\n"
                          "Tu clave tiene %d caracteres. Si son menos de 70, no se pego completa.\n"
                          "Si esta completa, es un problema de permisos de la cuenta de NVIDIA que les pasa a muchas cuentas nuevas.\n"
                          "Que hacer:\n"
                          "  1) Crea una clave nueva en build.nvidia.com y corre:  py builder\\analoghm_builder.py --clave\n"
                          "  2) O usa OpenRouter: crea una clave gratis en openrouter.ai, corre el mismo comando y elige 2."
                          % (e.codigo, e.texto[:200], len(clave)))
                fallo("La API rechazo tu clave (%s). Corre el programa con --clave para poner una nueva.\n%s"
                      % (e.codigo, e.texto[:300]))
            if e.codigo == 400 and "token" in e.texto.lower() and max_tokens > 16384:
                aviso("La API no acepta %d tokens de salida; pruebo con 16384." % max_tokens)
                max_tokens = 16384
                cfg["max_tokens"] = 16384
                continue
            if e.codigo in (0, 429, 500, 502, 503, 504) and intento < 6:
                aviso("La API respondio %s (limite o servidor ocupado). Espero %d s y reintento..." % (e.codigo or "sin conexion", espera))
                time.sleep(espera)
                espera = min(espera * 2, 300)
                continue
            fallo("La API respondio un error:\n%s" % e)
        except (TimeoutError, OSError) as e:
            if intento < 6:
                aviso("Se corto la conexion (%s). Espero %d s y reintento..." % (e, espera))
                time.sleep(espera)
                espera = min(espera * 2, 300)
                continue
            fallo("No pude hablar con la API: %s" % e)
    fallo("La API no respondio despues de varios intentos.")


# ---------------------------------------------------------------------------
# Leer los archivos de la respuesta
# ---------------------------------------------------------------------------
PATRON = re.compile(r"<<<\s*ARCHIVO\s*:\s*(.+?)\s*>>>[ \t]*\r?\n(.*?)\r?\n?[ \t]*<<<\s*FIN\s*>>>", re.S | re.I)


def extraer_archivos(texto):
    texto = re.sub(r"<think>.*?</think>", "", texto, flags=re.S)
    archivos = {}
    for m in PATRON.finditer(texto):
        ruta = ruta_segura(m.group(1))
        if ruta is None:
            aviso("Nemotron pidio escribir en una ruta no permitida (%s); la ignoro." % m.group(1).strip()[:80])
            continue
        cuerpo = m.group(2)
        lineas = cuerpo.split("\n")
        if lineas and lineas[0].strip().startswith("```"):
            lineas = lineas[1:]
            while lineas and not lineas[-1].strip():
                lineas.pop()
            if lineas and lineas[-1].strip() == "```":
                lineas = lineas[:-1]
        archivos[ruta] = "\n".join(lineas).rstrip() + "\n"
    return archivos


def escribir(raiz, rel, txt):
    ruta = os.path.join(raiz, *rel.split("/"))
    os.makedirs(os.path.dirname(ruta), exist_ok=True)
    with open(ruta, "w", encoding="utf-8", newline="\n") as f:
        f.write(txt)


# ---------------------------------------------------------------------------
# Cuaderno de lecciones: lo que Nemotron aprende al arreglar sus propios errores
# ---------------------------------------------------------------------------
def ruta_lecciones_local():
    return os.path.join(carpeta_config(), "lecciones.md")


def _clave_leccion(linea):
    t = unicodedata.normalize("NFKD", linea.lower())
    return re.sub(r"[^a-z0-9]+", " ", t.encode("ascii", "ignore").decode()).strip()


def leer_lecciones(raiz):
    """Lecciones del repositorio (las ve Claude) y de esta PC (sirven en todas las ramas), sin repetir."""
    vistas, salida = set(), []
    for ruta in (os.path.join(raiz, *LECCIONES.split("/")), ruta_lecciones_local()):
        if not os.path.exists(ruta):
            continue
        with open(ruta, encoding="utf-8", errors="replace") as f:
            for linea in f:
                linea = linea.strip()
                k = _clave_leccion(linea)
                if linea.startswith("- ") and k and k not in vistas:
                    vistas.add(k)
                    salida.append(linea)
    return salida[-MAX_LECCIONES:]


def _anotar(ruta, nuevas):
    os.makedirs(os.path.dirname(ruta), exist_ok=True)
    nuevo = not os.path.exists(ruta)
    with open(ruta, "a", encoding="utf-8", newline="\n") as f:
        if nuevo:
            f.write("# Lecciones que Nemotron aprendio solo (las escribe el Plugin Builder)\n\n"
                    "Cada linea es un error que Nemotron cometio y despues arreglo solo. Se le dan en cada paso para que no lo repita.\n"
                    "Claude las revisa y pasa las buenas a reglas.md.\n\n")
        for l in nuevas:
            f.write(l + "\n")


def aprender(raiz, cfg, clave, errores, diff):
    """Nemotron escribe de 1 a 3 lecciones cortas a partir de sus errores y del arreglo que funciono."""
    existentes = leer_lecciones(raiz)
    reglas = leer_archivo(raiz, "builder/reglas.md") or ""
    mensajes = [
        {"role": "system", "content": "Eres el programador de plugins de audio de AnalogHM (C++17 y JUCE 8). "
                                      "Escribes lecciones cortas para no repetir tus propios errores."},
        {"role": "user", "content":
            "Tu codigo fallo en GitHub con estos errores:\n```\n%s\n```\n\nEste arreglo tuyo funciono (diff):\n```diff\n%s\n```\n\n"
            "Reglas y lecciones que ya tienes (no las repitas):\n%s\n%s\n\n"
            "Escribe de 1 a 3 lecciones NUEVAS que te sirvan en cualquier plugin futuro. Cada leccion en UNA linea que empiece con \"- \", "
            "en espanol sin tildes, concreta: que funcion o tipo de JUCE/C++, que estaba mal y como se hace bien "
            "(por ejemplo: \"- juce::X::y devuelve void: ...\"). Nada de lecciones vagas como \"revisar mejor el codigo\". "
            "Si el error fue un descuido que no se repite (un nombre mal escrito), o ya esta en las reglas, escribe solo: NADA"
            % ("\n".join(errores[:30]), diff[:12000], reglas[-6000:], "\n".join(existentes))},
    ]
    try:
        texto, _ = llamar_nemotron(cfg, clave, mensajes)
    except SystemExit:
        aviso("No pude pedirle la leccion a Nemotron; sigo sin ella.")
        return []
    texto = re.sub(r"<think>.*?</think>", "", texto, flags=re.S)
    vistas = {_clave_leccion(l) for l in existentes}
    nuevas = []
    for linea in texto.splitlines():
        linea = linea.strip()
        if not linea.startswith("- "):
            continue
        linea = unicodedata.normalize("NFKD", linea).encode("ascii", "ignore").decode()   # solo ASCII
        k = _clave_leccion(linea)
        if 20 <= len(linea) <= 400 and k not in vistas:
            vistas.add(k)
            nuevas.append(linea)
    nuevas = nuevas[:3]
    if nuevas:
        _anotar(ruta_lecciones_local(), nuevas)
        _anotar(os.path.join(raiz, *LECCIONES.split("/")), nuevas)
    return nuevas


# ---------------------------------------------------------------------------
# GitHub: esperar la compilacion y leer los errores (API publica, sin clave)
# ---------------------------------------------------------------------------
_etags = {}


def github_api(ruta):
    """GET a la API publica de GitHub. Usa ETag: si nada cambio, la respuesta no gasta del limite sin clave."""
    url = (os.environ.get("ANALOGHM_GITHUB_API") or "https://api.github.com") + ruta   # variable solo para pruebas
    enc = {"Accept": "application/vnd.github+json", "User-Agent": "AnalogHM-Plugin-Builder/" + VERSION,
           "X-GitHub-Api-Version": "2022-11-28"}
    previo = _etags.get(url)
    if previo:
        enc["If-None-Match"] = previo[0]
    for intento in range(4):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=enc), timeout=30) as r:
                datos = json.loads(r.read().decode("utf-8"))
                if r.headers.get("ETag"):
                    _etags[url] = (r.headers["ETag"], datos)
                return datos
        except urllib.error.HTTPError as e:
            if e.code == 304 and previo:
                return previo[1]
            if e.code in (403, 429) and e.headers.get("X-RateLimit-Remaining") == "0":
                reset = int(e.headers.get("X-RateLimit-Reset") or 0)
                espera = max(30, min(3600, reset - int(time.time()) + 5))
                aviso("GitHub pide esperar (limite de consultas sin clave). Espero %d min..." % (espera // 60 + 1))
                time.sleep(espera)
                continue
            raise ErrorApi(e.code, e.read().decode("utf-8", "replace")[:300])
        except (urllib.error.URLError, TimeoutError, OSError) as e:
            if intento < 3:
                time.sleep(15)
                continue
            raise ErrorApi(0, str(e))
    raise ErrorApi(0, "GitHub no respondio")


def esperar_compilacion(dueno, repo, rama, sha, minutos=75):
    """Espera la corrida del flujo de Nemotron para ese commit. Devuelve la corrida terminada o None."""
    info("\nEsperando la compilacion en GitHub (reviso cada minuto; suele tardar de 10 a 20 min)...")
    ruta = "/repos/%s/%s/actions/runs?branch=%s&per_page=20" % (dueno, repo, urllib.parse.quote(rama, safe=""))
    nombres = {"queued": "en cola", "waiting": "en cola", "pending": "en cola", "in_progress": "compilando", "completed": "terminado"}
    inicio, ultimo = time.time(), None
    while time.time() - inicio < minutos * 60:
        try:
            datos = github_api(ruta)
        except ErrorApi as e:
            aviso("No pude consultar GitHub (%s); reintento en un minuto." % e)
            time.sleep(60)
            continue
        corrida = next((r for r in datos.get("workflow_runs", []) if r.get("head_sha") == sha and r.get("name") == NOMBRE_FLUJO), None)
        estado = corrida["status"] if corrida else "sin empezar"
        if estado != ultimo:
            info("    [%s] %s" % (time.strftime("%H:%M"), nombres.get(estado, estado)))
            ultimo = estado
        if corrida and corrida.get("status") == "completed":
            return corrida
        time.sleep(float(os.environ.get("ANALOGHM_BUILDER_ESPERA", "60")))
    return None


def leer_resultado(dueno, repo, corrida):
    """('verde' | 'faltan' | 'rojo', [lineas de error])"""
    jobs = github_api("/repos/%s/%s/actions/runs/%d/jobs?per_page=100" % (dueno, repo, corrida["id"])).get("jobs", [])
    compilo = [j for j in jobs if (j.get("name") or "").lower().startswith("build") and j.get("conclusion") not in (None, "skipped")]
    if corrida.get("conclusion") == "success":
        return ("verde" if compilo else "faltan"), []
    job = next((j for j in jobs if j.get("name") == JOB_ERRORES), None)
    if not job:
        return "rojo", []
    m = re.search(r"/check-runs/(\d+)", job.get("check_run_url") or "")
    ident = int(m.group(1)) if m else job["id"]
    notas = github_api("/repos/%s/%s/check-runs/%d/annotations?per_page=50" % (dueno, repo, ident))
    errores = []
    for n in notas if isinstance(notas, list) else []:
        if (n.get("title") or "").startswith(JOB_ERRORES):
            errores.extend(x for x in (n.get("message") or "").splitlines() if x.strip() and not x.startswith("No encontre"))
    return "rojo", errores


def archivos_del_plan(pasos):
    todos = []
    for p in pasos:
        for a in p.archivos:
            if a not in todos:
                todos.append(a)
    return todos


def hacer_arreglo(raiz, nombre, general, pasos, errores, intento, cfg, clave):
    """Nemotron corrige su propio codigo con los errores de GitHub. Devuelve True si guardo cambios."""
    permitidos = archivos_del_plan(pasos)
    partes = ["# Proyecto\n" + general,
              "# Arreglo automatico %d\n"
              "GitHub compilo tu codigo y fallo. Estos son los errores del compilador y las pruebas que fallan, tal cual:\n"
              "```\n%s\n```\n"
              "Como lo hace Claude: lee cada error (archivo, linea y que dice) y busca la causa, no solo el sintoma. "
              "Si varios errores vienen de uno solo (por ejemplo una clase mal declarada), arregla ese. "
              "Si falla una prueba, decide con el plan si el error esta en el procesador o en la prueba. "
              "Cambia SOLO lo necesario y deja todo lo demas exactamente igual." % (intento, "\n".join(errores[:40]))]
    for rel in permitidos:
        txt = leer_archivo(raiz, rel)
        if txt is not None:
            partes.append("# Version actual de %s\n```\n%s\n```" % (rel, txt))
    partes.append("# Que entregar\nEntrega SOLO los archivos que cambias, de esta lista, cada uno COMPLETO:\n" +
                  "\n".join("- " + a for a in permitidos) +
                  "\n\nFormato exacto, sin nada mas fuera de los bloques:\n<<<ARCHIVO: ruta/del/archivo>>>\n(contenido completo)\n<<<FIN>>>")
    info("\n--- Arreglo automatico %d (%d errores) ---" % (intento, len(errores)))
    for e in errores[:6]:
        info("    " + e[:160])
    inicio = time.time()
    texto, fin = llamar_nemotron(cfg, clave, [{"role": "system", "content": cargar_reglas(raiz)}, {"role": "user", "content": "\n\n".join(partes)}])
    info("    Respuesta en %d s." % (time.time() - inicio))
    rel_resp = posixpath.join(CARPETA_PLANES, nombre, "respuestas", "arreglo-%d-%s.md" % (intento, time.strftime("%Y%m%d-%H%M")))
    escribir(raiz, rel_resp, "# Arreglo automatico %d de Nemotron\n\n## Errores\n```\n%s\n```\n\n## Respuesta\n%s\n"
             % (intento, "\n".join(errores[:40]), texto))
    archivos = extraer_archivos(texto)
    cambiados = [r for r in archivos if r in permitidos]
    for r in archivos:
        if r not in permitidos:
            aviso("Nemotron quiso escribir %s, que no es de este plan; lo ignoro." % r)
    if fin == "length":
        aviso("La respuesta se corto por largo; no la uso.")
        cambiados = []
    for r in cambiados:
        escribir(raiz, r, archivos[r])
    git("add", "--", rel_resp, *cambiados, raiz=raiz)
    if not cambiados or not git("diff", "--cached", "--name-only", "--", *cambiados, raiz=raiz):
        if git("diff", "--cached", "--name-only", raiz=raiz):
            git("commit", "-m", "Nemotron arreglo automatico %d: no encontro que cambiar [skip ci]" % intento, raiz=raiz)
        aviso("Nemotron no cambio ningun archivo.")
        return False
    git("commit", "-m", "Nemotron arreglo automatico %d: %s" % (intento, (errores[0] if errores else "errores")[:90]),
        "-m", "Escrito por Nemotron 3 Ultra con AnalogHM Plugin Builder " + VERSION, raiz=raiz)
    info("    Guardado: " + ", ".join(cambiados))
    return True


def autocorregir(raiz, nombre, rama, general, pasos, cfg, clave, intentos):
    """Espera la compilacion; si falla, Nemotron se corrige solo hasta `intentos` veces.
    Devuelve True (compila), False (no pudo) o None (no habia que compilar o no se pudo esperar)."""
    dueno, repo = repo_github(raiz)
    if not dueno:
        return None
    antes = git("rev-parse", "HEAD", raiz=raiz)
    todos_errores = []
    for vuelta in range(intentos + 1):
        sha = git("rev-parse", "HEAD", raiz=raiz)
        corrida = esperar_compilacion(dueno, repo, rama, sha)
        if not corrida:
            aviso("La compilacion tarda demasiado; dejo de esperar. Mirala en GitHub.")
            return None
        try:
            estado, errores = leer_resultado(dueno, repo, corrida)
        except ErrorApi as e:
            aviso("No pude leer el resultado de la compilacion (%s)." % e)
            return None
        info("    Resultado: %s" % corrida.get("html_url", ""))
        if estado == "verde":
            info("\nGitHub compilo %s y las pruebas pasaron." % nombre)
            if todos_errores:
                diff = git("diff", antes, "HEAD", "--", *archivos_del_plan(pasos), raiz=raiz, check=False)
                info("Nemotron anota lo que aprendio de este arreglo...")
                nuevas = aprender(raiz, cfg, clave, todos_errores, diff)
                for l in nuevas:
                    info("    Leccion: " + l[2:])
                if nuevas:
                    git("add", "--", LECCIONES, raiz=raiz)
                    git("commit", "-m", "Nemotron aprendio %d leccion(es) arreglando %s [skip ci]" % (len(nuevas), nombre), raiz=raiz)
                    git("push", "origin", rama, raiz=raiz, capturar=False)
            return True
        if estado == "faltan":
            info("GitHub todavia no compila %s: faltan archivos del plan." % nombre)
            return None
        if not errores:
            aviso("La compilacion fallo, pero no encontre los errores del compilador.")
            return False
        if vuelta >= intentos:
            break
        # si Claude subio algo nuevo mientras tanto, eso va primero
        git("fetch", "origin", "+refs/heads/%s:refs/remotes/origin/%s" % (rama, rama), raiz=raiz)
        if git("rev-parse", "origin/" + rama, raiz=raiz) != sha:
            info("Claude subio cambios a %s mientras compilaba; esos van primero." % rama)
            return None
        todos_errores.extend(errores)
        if not hacer_arreglo(raiz, nombre, general, pasos, errores, vuelta + 1, cfg, clave):
            break
        info("Subiendo el arreglo a GitHub...")
        git("push", "origin", rama, raiz=raiz, capturar=False)
    git("push", "origin", rama, raiz=raiz, check=False, capturar=False)   # sube las respuestas para que Claude las vea
    info("\nNemotron no pudo arreglarlo solo en %d intento(s)." % intentos)
    return False


# ---------------------------------------------------------------------------
# Programa principal
# ---------------------------------------------------------------------------
def hacer_paso(raiz, nombre, general, paso, cfg, clave):
    info("\n--- Paso %d: %s ---" % (paso.numero, paso.titulo))
    info("    Archivos: " + ", ".join(paso.archivos))
    inicio = time.time()
    texto, fin = llamar_nemotron(cfg, clave, armar_mensajes(raiz, general, paso))
    info("    Respuesta en %d s (%d caracteres)." % (time.time() - inicio, len(texto)))

    rel_resp = posixpath.join(CARPETA_PLANES, nombre, "respuestas", "paso-%d.md" % paso.numero)
    escribir(raiz, rel_resp, "# Respuesta de Nemotron, paso %d: %s\n\n%s\n" % (paso.numero, paso.titulo, texto))
    tocados = [rel_resp]

    archivos = extraer_archivos(texto)
    extra = [r for r in archivos if r not in paso.archivos]
    faltan = [r for r in paso.archivos if r not in archivos]
    for r in extra:
        aviso("Nemotron escribio %s, que este paso no permite; lo ignoro." % r)
    ok = not faltan and fin != "length"
    if fin == "length":
        aviso("La respuesta se corto por largo (limite de tokens).")
    if faltan:
        aviso("Faltan archivos en la respuesta: " + ", ".join(faltan))
    if ok:
        for r in paso.archivos:
            escribir(raiz, r, archivos[r])
            tocados.append(r)
        tocados.append(marcar_hecho(raiz, nombre, paso.numero))
        mensaje = "Nemotron paso %d: %s" % (paso.numero, paso.titulo)
    else:
        mensaje = "Nemotron paso %d: respuesta incompleta (para revisar)" % paso.numero
    git("add", "--", *tocados, raiz=raiz)
    if not git("diff", "--cached", "--name-only", raiz=raiz):
        info("    Nemotron dio la misma respuesta que ya estaba guardada; no hay nada nuevo.")
        return ok
    git("commit", "-m", mensaje, "-m", "Escrito por Nemotron 3 Ultra con AnalogHM Plugin Builder " + VERSION, raiz=raiz)
    info("    " + ("Listo: " if ok else "Guardado para revisar: ") + mensaje)
    return ok


def correr_plan(raiz, nombre, cfg, clave, repetir=(), sin_subir=False, callado=False, intentos=3):
    """Hace los pasos pendientes de un plan, los sube y espera la compilacion (se corrige solo si falla).
    Devuelve True si hubo pasos."""
    rama = preparar_rama(raiz, nombre)
    general, pasos = leer_plan(raiz, nombre)
    hechos = progreso(raiz, nombre) - set(repetir)
    pendientes = [p for p in pasos if p.numero not in hechos]
    if not pendientes:
        if not callado:
            info("Plan %s: %d pasos, ninguno pendiente. Si Claude agrega pasos nuevos, vuelve a correr el programa."
                 % (nombre, len(pasos)))
        return False
    info("Plan %s: %d pasos, %d pendientes. Proveedor: %s"
         % (nombre, len(pasos), len(pendientes), PROVEEDORES[cfg.get("proveedor", "nvidia")]["nombre"]))

    todo_bien = True
    hechos_ahora = 0
    for paso in pendientes:
        try:
            ok = hacer_paso(raiz, nombre, general, paso, cfg, clave)
        except SystemExit:
            if not hechos_ahora:
                raise
            todo_bien = False
            info("\nEl paso %d no se pudo hacer; subo los que ya estan listos." % paso.numero)
            break
        hechos_ahora += 1
        if not ok:
            todo_bien = False
            info("\nMe detengo aqui para que Claude revise la respuesta del paso %d." % paso.numero)
            break

    dueno, repo = repo_github(raiz)
    if sin_subir:
        info("\nNo subi nada (--sin-subir). Los commits estan en tu rama local %s." % rama)
    else:
        info("\nSubiendo a GitHub... Si se abre una ventana de GitHub, inicia sesion y no cierres esta.")
        git("push", "origin", rama, raiz=raiz, capturar=False)
        if dueno:
            info("Compilacion en GitHub: https://github.com/%s/%s/actions?query=branch%%3A%s"
                 % (dueno, repo, rama.replace("/", "%2F")))
    if todo_bien and not sin_subir and intentos > 0:
        compila = autocorregir(raiz, nombre, rama, general, pasos, cfg, clave, intentos)
        if compila is True:
            info("\n" + ("Listo: %s compila y pasa sus pruebas. Claude lo revisa cuando quieras." % nombre if callado
                          else "Listo: %s compila y pasa sus pruebas. Dile a Claude: \"Nemotron termino %s\" si quieres que lo revise." % (nombre, nombre)))
            return True
        if compila is False:
            info("\n" + ("Claude lo ve solo." if callado else "Dile a Claude: \"Nemotron no pudo arreglar %s\"." % nombre))
            return True
    if callado:
        info("\n" + ("Terminado. Claude revisa %s solo; no tienes que hacer nada." % nombre if todo_bien
                     else "Un paso de %s quedo para revisar; Claude lo ve solo." % nombre))
    else:
        info("\n" + ("Terminado. Dile a Claude: \"Nemotron termino %s\" para que lo revise." % nombre if todo_bien
                     else "Dile a Claude: \"Revisa el paso que fallo en %s\"." % nombre))
    return True


def ramas_remotas(raiz):
    """Devuelve {plan: sha} de las ramas nemotron/* en GitHub."""
    salida = git("ls-remote", "--heads", "origin", "refs/heads/" + RAMA_PREFIJO + "*", raiz=raiz)
    prefijo = "refs/heads/" + RAMA_PREFIJO
    planes = {}
    for linea in salida.splitlines():
        partes = linea.split()
        if len(partes) == 2 and partes[1].startswith(prefijo):
            nombre = partes[1][len(prefijo):]
            if re.match(r"^[A-Za-z0-9_\-]+$", nombre):
                planes[nombre] = partes[0]
    return planes


def vigilar(raiz, cfg, clave, cada, intentos=3):
    info("=== Modo vigilar ===")
    info("Deja esta ventana abierta y la PC encendida. Cada vez que Claude suba un plan o una correccion,")
    info("se la paso a Nemotron y subo el codigo solo. Para salir pulsa Ctrl+C.\n")
    vistos = {}
    avisado = False
    while True:
        try:
            remotos = ramas_remotas(raiz)
            for nombre, sha in sorted(remotos.items()):
                if vistos.get(nombre) == sha:
                    continue
                try:
                    if correr_plan(raiz, nombre, cfg, clave, callado=True, intentos=intentos):
                        info("\n[%s] Sigo vigilando...\n" % time.strftime("%H:%M"))
                except SystemExit:
                    info("\n[%s] Ese plan fallo. Lo vuelvo a intentar cuando Claude suba algo nuevo.\n"
                         % time.strftime("%H:%M"))
                vistos[nombre] = ramas_remotas(raiz).get(nombre, sha)
            if not avisado:
                info("[%s] Todo al dia. Esperando instrucciones de Claude..." % time.strftime("%H:%M"))
                avisado = True
        except SystemExit:
            info("[%s] No pude revisar GitHub; lo intento de nuevo en un rato." % time.strftime("%H:%M"))
        time.sleep(cada)


def main():
    if sys.version_info < (3, 9):
        fallo("Necesitas Python 3.9 o mas nuevo.")
    try:
        sys.stdout.reconfigure(encoding="utf-8")
    except Exception:
        pass
    ap = argparse.ArgumentParser(description="AnalogHM Plugin Builder: Claude planea, Nemotron escribe el codigo.")
    ap.add_argument("--plan", help="nombre del plan (por ejemplo TopTrim)")
    ap.add_argument("--repetir", type=int, action="append", default=[], help="vuelve a hacer este paso")
    ap.add_argument("--clave", action="store_true", help="cambia tu clave o el proveedor")
    ap.add_argument("--sin-subir", action="store_true", help="no sube los cambios a GitHub")
    ap.add_argument("--vigilar", action="store_true", help="se queda esperando los planes de Claude y los hace solo")
    ap.add_argument("--cada", type=int, default=60, help="segundos entre revisiones en modo vigilar (minimo 30)")
    ap.add_argument("--intentos", type=int, default=3, help="veces que Nemotron intenta corregirse solo si GitHub no compila (0 = nunca)")
    ap.add_argument("--arreglar", action="store_true", help="solo espera la ultima compilacion del plan y, si falla, Nemotron se corrige")
    args = ap.parse_args()

    info("AnalogHM Plugin Builder %s  (Claude planea, Nemotron escribe)\n" % VERSION)
    raiz = raiz_repo()

    cfg, clave = cargar_config()
    if args.clave or not clave:
        cfg, clave = pedir_clave(cfg)
        if args.clave and not args.plan and not args.vigilar:
            return

    intentos = max(0, min(5, args.intentos))
    if args.vigilar:
        vigilar(raiz, cfg, clave, max(30, args.cada), intentos)
        return

    nombre = args.plan
    if not nombre:
        planes = planes_remotos(raiz)
        if not planes:
            fallo("No hay planes todavia. Pidele a Claude que te prepare uno.")
        info("Planes disponibles:")
        for i, p in enumerate(planes, 1):
            info("  %d) %s" % (i, p))
        op = input("Elige el numero del plan: ").strip()
        if not op.isdigit() or not 1 <= int(op) <= len(planes):
            fallo("Opcion no valida.")
        nombre = planes[int(op) - 1]
    if not re.match(r"^[A-Za-z0-9_\-]+$", nombre):
        fallo("Nombre de plan no valido: %s" % nombre)

    if args.arreglar:
        rama = preparar_rama(raiz, nombre)
        general, pasos = leer_plan(raiz, nombre)
        r = autocorregir(raiz, nombre, rama, general, pasos, cfg, clave, max(1, intentos))
        info("\n" + {True: "Listo: %s compila y pasa sus pruebas." % nombre,
                      False: "Dile a Claude: \"Nemotron no pudo arreglar %s\"." % nombre}.get(r, "No habia nada que arreglar."))
        return
    correr_plan(raiz, nombre, cfg, clave, repetir=args.repetir, sin_subir=args.sin_subir, intentos=intentos)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nCancelado.")
        raise SystemExit(130)
