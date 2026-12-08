#pragma once

struct Oiseau {
  float x, y, vx, phase;
  uint8_t type;
  bool actif;
};
Oiseau oiseaux[MAX_OISEAUX];
uint16_t compteurOiseau = 0;
uint8_t typeSuivant = 1;

void viderOiseaux() {
  for (int i = 0; i < MAX_OISEAUX; i++) oiseaux[i].actif = false;
  compteurOiseau = 0;
  typeSuivant = 1;
}

void creerOiseau() {
  for (int i = 0; i < MAX_OISEAUX; i++) {
    if (oiseaux[i].actif) continue;
    Oiseau &o = oiseaux[i];
    o.actif = true;
    o.type = typeSuivant;
    o.x = cam + LARGEUR_ECRAN;
    o.phase = 0;
    if (o.type == 1) { o.vx = -3.0; o.y = 44; }
    else             { o.vx = -1.0; o.y = 38; }
    typeSuivant = (typeSuivant == 1) ? 2 : 1;
    return;
  }
}

void majOiseaux() {
  if (++compteurOiseau >= monde->framesEntreOiseaux) {
    compteurOiseau = 0;
    creerOiseau();
  }
  for (int i = 0; i < MAX_OISEAUX; i++) {
    Oiseau &o = oiseaux[i];
    if (!o.actif) continue;
    o.x += o.vx;
    if (o.type == 2) {
      o.phase += 0.12;
      o.y = 38 + 8 * sinf(o.phase);
    }
    if (o.x < cam - 8) o.actif = false;
  }
}