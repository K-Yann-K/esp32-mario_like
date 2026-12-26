#include <Wire.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"
#include "monde_1.h"
#include "monde_2.h"
#include "monde_3.h"
#include "monde_secret.h"

const Monde* const mondes[NB_NIVEAUX] = {&MONDE_1, &MONDE_2, &MONDE_3};

const Monde* const mondes[NB_NIVEAUX] = {&MONDE_1, &MONDE_2};

const Monde* const mondeSecret = &MONDE_SECRET;

Etat etat = JEU;
int vies = 3;
int niveau = 1;
int compteurTransition = 0;

const Monde* monde = &MONDE_1;
bool piecePrise[MAX_PIECES];
int nbPrises = 0;

float x = 10, y = SOL_Y - 8, vx = 0, vy = 0;
int cam = 0;
uint8_t image = 0;
bool gauche = false, droite = false, sautDemande = false, auSol = true;
uint32_t frame = 0, prochaine = 0;
bool sageVaincu = false;
char saisie[MAX_SAISIE + 1] = "";
int nbSaisie = 0;
int chronoFrames = 0;
bool tuyauActif = false;
int tuyauX = 0;
int pasRestant = 0;
int pasDir = 0;
char fileCmd[MAX_CMD];
int nbCmd = 0;
const char* dernierMode = nullptr;

#include "oiseaux.h"
#include "reseau.h"
#include "affichage.h"

void majCamera() {
  cam = constrain((int)x - DECALAGE_CAMERA, 0, CAMERA_MAX);
}

void replacer() {
  x = 10; y = SOL_Y - 8; vx = 0; vy = 0;
  auSol = true;
  sautDemande = false;
  majCamera();
  viderOiseaux();
  for (int i = 0; i < MAX_PIECES; i++) piecePrise[i] = false;
  nbPrises = 0;
  tuyauActif = false;
  pasRestant = 0;
  nbCmd = 0;
}

void chargerMonde(const Monde* m, int numero) {
  niveau = numero;
  monde = m;
  chronoFrames = m->chronoSec * 1000 / PERIODE_FRAME;
  replacer();
}

void chargerNiveau(int n) {
  chargerMonde(mondes[n - 1], n);
}

void echecSecret() {
  chargerNiveau(niveau);
  etat = TRANSITION;
  compteurTransition = FRAMES_TRANSITION;
}

void entrerSecret() {
  chargerMonde(mondeSecret, niveau);
  etat = TRANSITION;
  compteurTransition = FRAMES_TRANSITION;
}

void nouvellePartie() {
  vies = 3;
  chargerNiveau(1);
  etat = JEU;
}

void perdreVie() {
  if (monde->secret) { echecSecret(); return; }
  vies--;
  if (vies <= 0) etat = GAME_OVER;
  else replacer();
}

int issueReponse() {
  int debut = 0;
  int fin = nbSaisie;
  while (debut < fin && saisie[debut] == ' ') debut++;
  while (fin > debut && saisie[fin - 1] == ' ') fin--;
  for (int i = 0; i < monde->sage->nbReponses; i++) {
    const char* r = monde->sage->reponses[i].texte;
    if ((int)strlen(r) == fin - debut && strncmp(saisie + debut, r, fin - debut) == 0) {
      return monde->sage->reponses[i].issue;
    }
  }
  return 0;
}

void entrerEnigme() {
  etat = ENIGME;
  nbSaisie = 0;
  saisie[0] = 0;
  gauche = droite = sautDemande = false;
}

void validerReponse() {
  int issue = issueReponse();
  if (issue == 0) {
    perdreVie();
    if (etat == ENIGME) etat = JEU;
  } else {
    sageVaincu = true;
    etat = JEU;
    if (issue == ISSUE_TUYAU) {
      tuyauX = monde->sage->x - 4;
      tuyauActif = true;
      x = tuyauX - 12;
      majCamera();
    }
  }
}

void traiterTexte(char c) {
  if (etat != ENIGME) return;
  if (c == '\n' || c == '\r') { validerReponse(); return; }
  if (c == '\b' || c == 127) {
    if (nbSaisie > 0) saisie[--nbSaisie] = 0;
    return;
  }
  if (c >= 32 && c < 127 && nbSaisie < MAX_SAISIE) {
    saisie[nbSaisie++] = tolower(c);
    saisie[nbSaisie] = 0;
  }
}

bool touche(float ax, float ay, float bx, float by) {
  return ax + 1 < bx + 7 && ax + 7 > bx + 1 && ay + 1 < by + 7 && ay + 7 > by + 1;
}

void verifierCollisions() {
  for (int i = 0; i < monde->nbCactus; i++) {
    if (touche(x, y, monde->cactusX[i], SOL_Y - 8)) {
      perdreVie();
      return;
    }
  }
  for (int i = 0; i < MAX_OISEAUX; i++) {
    if (oiseaux[i].actif && touche(x, y, oiseaux[i].x, oiseaux[i].y)) {
      perdreVie();
      return;
    }
  }
  if (monde->sage && !sageVaincu) {
    int mx = monde->sage->x;
    if (x + 7 > mx && x + 1 < mx + 8) {
      entrerEnigme();
      return;
    }
  }
  if (tuyauActif && x + 7 > tuyauX && x + 1 < tuyauX + TUYAU_L && y + 8 > SOL_Y - TUYAU_H + 2) {
    entrerSecret();
    return;
  }
  for (int i = 0; i < monde->nbPieces; i++) {
    if (!piecePrise[i] && touche(x, y, monde->piecesX[i], monde->piecesY[i])) {
      piecePrise[i] = true;
      nbPrises++;
    }
  }
  if (x + 8 >= monde->flagX + 2) {
    if (monde->secret) {
      etat = VICTOIRE;
    } else if (niveau < NB_NIVEAUX) {
      chargerNiveau(niveau + 1);
      etat = TRANSITION;
      compteurTransition = FRAMES_TRANSITION;
    } else {
      etat = VICTOIRE;
    }
  }
}

void traiterLettre(char c) {
  if (monde->secret && etat == JEU && strchr("GgDdS", c)) return;
  switch (c) {
    case 'G': gauche = true;  break;
    case 'g': gauche = false; break;
    case 'D': droite = true;  break;
    case 'd': droite = false; break;
    case 'S':
      if (etat == JEU) sautDemande = true;
      else if (etat == GAME_OVER || etat == VICTOIRE) nouvellePartie();
      break;
    case 'P':
      if (etat == JEU) etat = PAUSE;
      else if (etat == PAUSE) etat = JEU;
      break;
    case 'R':
    case 'L':
    case 'J':
      if (etat == JEU && monde->secret && nbCmd < MAX_CMD) fileCmd[nbCmd++] = c;
      break;
  }
}

void lancerCommande() {
  if (pasRestant > 0 || !auSol || nbCmd == 0) return;
  char c = fileCmd[0];
  for (int i = 1; i < nbCmd; i++) fileCmd[i - 1] = fileCmd[i];
  nbCmd--;
  if (c == 'R')      { pasDir = 1;  pasRestant = PAS_FRAMES; }
  else if (c == 'L') { pasDir = -1; pasRestant = PAS_FRAMES; }
  else if (c == 'J') { pasDir = 1;  pasRestant = SAUT_AVANT_FRAMES; sautDemande = true; }
}

const char* calculerMode() {
  if (etat == ENIGME) return "MODE:TEXTE";
  if (monde->secret && (etat == JEU || etat == PAUSE || etat == TRANSITION)) {
    return "MODE:COMMANDES";
  }
  return "MODE:JEU";
}

void moteur() {
  vx = 0;
  if (gauche) vx -= VIT_MARCHE;
  if (droite) vx += VIT_MARCHE;
  if (monde->secret) lancerCommande();
  if (pasRestant > 0) { vx += pasDir * VIT_MARCHE; pasRestant--; }
  x = constrain(x + vx, 0, LARGEUR_MONDE - 8);
  majCamera();

  if (sautDemande && auSol) { vy = VIT_SAUT; auSol = false; }
  sautDemande = false;

  vy = min(vy + GRAVITE, VIT_CHUTE_MAX);
  y += vy;

  if (y >= SOL_Y - 8) { y = SOL_Y - 8; vy = 0; auSol = true; }
  else auSol = false;
  if (y < PLAFOND) { y = PLAFOND; vy = max(vy, 0.0f); }

  if (!auSol) image = 2;
  else if (vx != 0) image = ((frame / 6) % 2) ? 0 : 1;
  else image = 0;
}

void setup() {
  demarrerEcran();
  chargerNiveau(1);
  demarrerReseau();
}

void loop() {
  if (millis() < prochaine) return;
  prochaine = millis() + PERIODE_FRAME;
  lireReseau();
  const char* mode = calculerMode();
  if (mode != dernierMode) {
    dernierMode = mode;
    envoyerClient(mode);
  }
  if (etat == TRANSITION) {
    if (--compteurTransition <= 0) etat = JEU;
  } else if (etat == JEU) {
    frame++;
    moteur();
    majOiseaux();
    verifierCollisions();
    if (etat == JEU && monde->chronoSec > 0 && --chronoFrames <= 0) echecSecret();
  }
  dessiner();
}