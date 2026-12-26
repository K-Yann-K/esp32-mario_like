#pragma once

const uint8_t ISSUE_BONNE = 1;
const uint8_t ISSUE_TUYAU = 2;

struct Reponse {
  const char* texte;
  uint8_t issue;
};

struct Sage {
  int x;
  const char* const* lignes;
  int nbLignes;
  const Reponse* reponses;
  int nbReponses;
};

struct Monde {
  int largeur;
  const int* cactusX;
  int nbCactus;
  const int* platX;
  const int* platY;
  const int* platL;
  int nbPlat;
  const int* piecesX;
  const int* piecesY;
  int nbPieces;
  int framesEntreOiseaux;
  bool oiseauRapide;
  int flagX;
  const Sage* sage;
  int chronoSec;
  bool secret;
};

enum Etat { JEU, PAUSE, TRANSITION, ENIGME, GAME_OVER, VICTOIRE };

const int SOL_Y = 56;
const int PLAFOND = 16;
const float VIT_MARCHE = 1.5;
const float GRAVITE = 0.5;
const float VIT_SAUT = -4.5;
const float VIT_CHUTE_MAX = 6.0;
const uint32_t PERIODE_FRAME = 33;

const int LARGEUR_ECRAN = 128;
const int DECALAGE_CAMERA = 48;
const int EPAISSEUR_PLAT = 4;

const int NB_NIVEAUX = 3;
const int MAX_OISEAUX = 4;
const int MAX_PIECES = 12;
const int MAX_SAISIE = 18;
const int TUYAU_L = 16;
const int TUYAU_H = 16;
const int FRAMES_TRANSITION = 60;

const int PAS_FRAMES = 10;
const int SAUT_AVANT_FRAMES = 18;
const int MAX_CMD = 16;