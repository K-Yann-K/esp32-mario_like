import json, queue, socket, sys, threading, unicodedata
import sounddevice as sd
from pynput import keyboard
from vosk import Model, KaldiRecognizer, SetLogLevel

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.4.1"
DOSSIER_MODELE = "vosk-model-small-fr-0.22"
VALIDATION_AUTO = True
SAISIE_CLAVIER = False
MAX_SAISIE = 18
COMMANDES_VOCALES = {"droite": "R", "gauche": "L", "saute": "J"}
GRAMMAIRE = json.dumps(list(COMMANDES_VOCALES) + ["[unk]"])

TOUCHES = {
    keyboard.Key.left: "G",  "q": "G",
    keyboard.Key.right: "D", "d": "D",
    keyboard.Key.up: "S",    "z": "S",
    keyboard.Key.esc: "P",   "p": "P",
}

s = socket.create_connection((IP, 5000), timeout=5)
s.settimeout(None)
s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
verrou = threading.Lock()
appuyees = set()
mode = "JEU"

def envoyer(octets):
    with verrou:
        s.sendall(octets)

def cle(key):
    return key.char.lower() if getattr(key, "char", None) else key

def lettre_active(l):
    return any(TOUCHES.get(k) == l for k in appuyees)

def envoyer_texte(key):
    if key == keyboard.Key.enter:
        if SAISIE_CLAVIER or not VALIDATION_AUTO:
            envoyer(b"~\n")
        return
    if not SAISIE_CLAVIER:
        return
    if key == keyboard.Key.backspace:
        envoyer(b"~\b")
    elif key == keyboard.Key.space:
        envoyer(b"~ ")
    else:
        c = getattr(key, "char", None)
        if c and c.isascii() and c.isprintable():
            envoyer(("~" + c).encode())

def on_press(key):
    if mode == "TEXTE":
        envoyer_texte(key)
        return
    if mode == "COMMANDES":
        if key == keyboard.Key.esc:
            envoyer(b"P")
        return
    k = cle(key)
    l = TOUCHES.get(k)
    if l is None or k in appuyees:
        return
    deja = lettre_active(l)
    appuyees.add(k)
    if not deja:
        envoyer(l.encode())

def on_release(key):
    if mode != "JEU":
        return
    k = cle(key)
    l = TOUCHES.get(k)
    if l is None or k not in appuyees:
        return
    appuyees.discard(k)
    if not lettre_active(l):
        envoyer(l.lower().encode())

def normaliser(texte):
    texte = unicodedata.normalize("NFD", texte.lower())
    texte = "".join(c for c in texte if unicodedata.category(c) != "Mn")
    return "".join(c for c in texte if c.isascii() and (c.isalpha() or c == " ")).strip()

def saisir(texte):
    for _ in range(MAX_SAISIE + 2):
        envoyer(b"~\b")
    for c in texte[:MAX_SAISIE]:
        envoyer(("~" + c).encode())
    if VALIDATION_AUTO:
        envoyer(b"~\n")

def commandes(texte):
    lettres = [COMMANDES_VOCALES[m] for m in texte.split() if m in COMMANDES_VOCALES]
    if lettres:
        print(f"[commandes : {' '.join(texte.split())}]")
        for l in lettres:
            envoyer(l.encode())

audio = queue.Queue()

def rappel_audio(indata, frames, temps, statut):
    audio.put(bytes(indata))

def ecoute_voix():
    SetLogLevel(-1)
    modele = Model(DOSSIER_MODELE)
    rec_libre = KaldiRecognizer(modele, 16000)
    rec_cmd = KaldiRecognizer(modele, 16000, GRAMMAIRE)
    print("[micro prêt]")
    precedent = "JEU"
    with sd.RawInputStream(samplerate=16000, blocksize=8000, dtype="int16",
                           channels=1, callback=rappel_audio):
        while True:
            data = audio.get()
            courant = mode
            if courant != precedent:
                rec_libre.Reset()
                rec_cmd.Reset()
                precedent = courant
            if courant == "TEXTE" and rec_libre.AcceptWaveform(data):
                texte = normaliser(json.loads(rec_libre.Result()).get("text", ""))
                if texte:
                    print(f"[entendu : {texte}]")
                    saisir(texte)
            elif courant == "COMMANDES" and rec_cmd.AcceptWaveform(data):
                commandes(json.loads(rec_cmd.Result()).get("text", ""))

threading.Thread(target=ecoute_voix, daemon=True).start()
keyboard.Listener(on_press=on_press, on_release=on_release).start()

tampon = ""
try:
    while True:
        data = s.recv(1024)
        if not data:
            print("ESP32 déconnecté")
            break
        tampon += data.decode(errors="replace")
        while "\n" in tampon:
            ligne, tampon = tampon.split("\n", 1)
            ligne = ligne.strip()
            if ligne in ("MODE:TEXTE", "MODE:COMMANDES", "MODE:JEU"):
                mode = ligne.split(":")[1]
                appuyees.clear()
                print(f"[mode {mode.lower()}]")
            elif ligne:
                print(ligne)
except KeyboardInterrupt:
    s.close()