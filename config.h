#pragma once

struct Monde {
  const int* cactusX;
  int nbCactus;
  const int* piecesX;
  const int* piecesY;
  int nbPieces;
  int framesEntreOiseaux;
  int flagX;
};

enum Etat { JEU, PAUSE, TRANSITION, GAME_OVER, VICTOIRE };

const int SOL_Y = 56;
const int PLAFOND = 16;
const float VIT_MARCHE = 1.5;
const float GRAVITE = 0.5;
const float VIT_SAUT = -4.5;
const float VIT_CHUTE_MAX = 6.0;
const uint32_t PERIODE_FRAME = 33;

const int LARGEUR_ECRAN = 128;
const int LARGEUR_MONDE = 384;
const int DECALAGE_CAMERA = 48;
const int CAMERA_MAX = LARGEUR_MONDE - LARGEUR_ECRAN;

const int NB_NIVEAUX = 2;
const int MAX_OISEAUX = 4;
const int MAX_PIECES = 12;
const int FRAMES_TRANSITION = 60;