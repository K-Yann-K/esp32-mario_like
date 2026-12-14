import socket, sys
from pynput import keyboard

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.4.1"

TOUCHES = {
    keyboard.Key.left: "G",  "q": "G",
    keyboard.Key.right: "D", "d": "D",
    keyboard.Key.up: "S",    "z": "S",
    keyboard.Key.esc: "P",   "p": "P",
}

s = socket.create_connection((IP, 5000), timeout=5)
s.settimeout(None)
s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
appuyees = set()
mode_texte = False

def cle(key):
    return key.char.lower() if getattr(key, "char", None) else key

def lettre_active(l):
    return any(TOUCHES.get(k) == l for k in appuyees)

def envoyer_texte(key):
    if key == keyboard.Key.enter:
        s.sendall(b"~\n")
    elif key == keyboard.Key.backspace:
        s.sendall(b"~\b")
    elif key == keyboard.Key.space:
        s.sendall(b"~ ")
    else:
        c = getattr(key, "char", None)
        if c and c.isascii() and c.isprintable():
            s.sendall(("~" + c).encode())

def on_press(key):
    if mode_texte:
        envoyer_texte(key)
        return
    k = cle(key)
    l = TOUCHES.get(k)
    if l is None or k in appuyees:
        return
    deja = lettre_active(l)
    appuyees.add(k)
    if not deja:
        s.sendall(l.encode())

def on_release(key):
    if mode_texte:
        return
    k = cle(key)
    l = TOUCHES.get(k)
    if l is None or k not in appuyees:
        return
    appuyees.discard(k)
    if not lettre_active(l):
        s.sendall(l.lower().encode())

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
            if ligne == "MODE:TEXTE":
                mode_texte = True
                appuyees.clear()
                print("[saisie : tape ta réponse puis Entrée]")
            elif ligne == "MODE:JEU":
                mode_texte = False
                appuyees.clear()
                print("[retour au jeu]")
            elif ligne:
                print(ligne)
except KeyboardInterrupt:
    s.close()