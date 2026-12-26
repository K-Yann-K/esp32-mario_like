#pragma once

const unsigned char PROGMEM stickman_fix[] = {0x3C,0x24,0x3C,0x18,0x5A,0x18,0x24,0x42};
const unsigned char PROGMEM stickman_marche[]   = {0x3C,0x24,0x3C,0x18,0x3A,0x18,0x28,0x48};
const unsigned char PROGMEM stickman_saut[]     = {0x3C,0x24,0x3C,0x7E,0x18,0x24,0x42,0x81};
const unsigned char* const SPRITES[3] = {stickman_fix, stickman_marche, stickman_saut};

const unsigned char PROGMEM CACTUS[] = {0x18,0x18,0x58,0x5A,0x5A,0x7E,0x18,0x18};

const unsigned char PROGMEM OISEAU_HAUT[] = {0x81,0xC3,0x66,0x3C,0x3C,0x18,0x00,0x00};
const unsigned char PROGMEM OISEAU_BAS[]  = {0x00,0x18,0x3C,0x7E,0xE7,0xC3,0x81,0x00};

const unsigned char PROGMEM PIECE_A[] = {0x3C,0x42,0x99,0x99,0x99,0x99,0x42,0x3C};
const unsigned char PROGMEM PIECE_B[] = {0x18,0x24,0x5A,0x5A,0x5A,0x5A,0x24,0x18};

const unsigned char PROGMEM SAGE[] = {0x18,0x3C,0xFF,0x3C,0x7E,0x7E,0xFF,0xE7};

const unsigned char PROGMEM DRAPEAU[] = {
  0x7C,0x7E,0x7C,0x78,0x70,0x40,0x40,0x40,
  0x40,0x40,0x40,0x40,0x40,0x40,0x40,0xE0
};

const unsigned char PROGMEM TUYAU[] = {
  0xFF,0xFF, 0x80,0x01, 0x80,0x01, 0xFF,0xFF,
  0x20,0x04, 0x20,0x04, 0x20,0x04, 0x20,0x04,
  0x20,0x04, 0x20,0x04, 0x20,0x04, 0x20,0x04,
  0x20,0x04, 0x20,0x04, 0x20,0x04, 0x20,0x04
};

Adafruit_SSD1306 ecran(128, 64, &Wire, -1, 400000UL, 400000UL);

void demarrerEcran() {
  Wire.begin(15, 18);
  ecran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  ecran.setTextColor(SSD1306_WHITE);
}

void dessiner() {
    if (etat == ENIGME) {
    ecran.clearDisplay();
    ecran.setTextSize(1);
    ecran.setCursor(37, 4);
    ecran.print("DEVINETTE");
    for (int i = 0; i < monde->sage->nbLignes; i++) {
      ecran.setCursor(0, 16 + 8 * i);
      ecran.print(monde->sage->lignes[i]);
    }
    ecran.setCursor(0, 56);
    ecran.print("> ");
    ecran.print(saisie);
    ecran.print((millis() / 500) % 2 ? "_" : " ");
    ecran.display();
    return;
  }

  if (etat == TRANSITION) {
    ecran.clearDisplay();
    ecran.setTextSize(2);
    if (monde->secret) {
      ecran.setCursor(28, 22);
      ecran.print("SECRET");
    } else {
      ecran.setCursor(22, 22);
      ecran.print("MONDE ");
      ecran.print(niveau);
    }
    ecran.setTextSize(1);
    if (monde->secret) {
      ecran.setCursor(25, 42);
      ecran.print(monde->chronoSec);
      ecran.print(" secondes !");
      ecran.setCursor(7, 52);
      ecran.print("droite gauche saute");
    } else if (monde->nbPieces > 0) {
      ecran.setCursor(10, 46);
      ecran.print("ramasse les pieces");
    } else if (monde->sage) {
      ecran.setCursor(22, 46);
      ecran.print("trouve le sage");
    }
    ecran.display();
    return;
  }

  ecran.clearDisplay();
  ecran.setTextSize(1);
  ecran.setCursor(2, 4);
  ecran.print(vies);
  ecran.print(vies > 1 ? " vies" : " vie");
  ecran.setCursor(50, 4);
  if (monde->secret) {
    ecran.print("T");
    ecran.print((chronoFrames * (int)PERIODE_FRAME + 999) / 1000);
  } else {
    ecran.print("M");
    ecran.print(niveau);
  }
  if (monde->nbPieces > 0) {
    ecran.drawBitmap(84, 4, PIECE_A, 8, 8, SSD1306_WHITE);
    ecran.setCursor(95, 4);
    ecran.print(nbPrises);
    ecran.print("/");
    ecran.print(monde->nbPieces);
  }

  ecran.drawFastHLine(0, SOL_Y, LARGEUR_ECRAN, SSD1306_WHITE);
  for (int sx = (16 - cam % 16) % 16; sx < LARGEUR_ECRAN; sx += 16) {
    ecran.drawFastHLine(sx, SOL_Y + 3, 3, SSD1306_WHITE);
  }

  for (int i = 0; i < monde->nbCactus; i++) {
    int sx = monde->cactusX[i] - cam;
    if (sx > -8 && sx < LARGEUR_ECRAN) {
      ecran.drawBitmap(sx, SOL_Y - 8, CACTUS, 8, 8, SSD1306_WHITE);
    }
  }
  for (int i = 0; i < monde->nbPlat; i++) {
    int sx = monde->platX[i] - cam;
    if (sx > -monde->platL[i] && sx < LARGEUR_ECRAN) {
      ecran.fillRect(sx, monde->platY[i], monde->platL[i], EPAISSEUR_PLAT, SSD1306_WHITE);
    }
  }

  if (monde->sage && !sageVaincu) {
    int sx = monde->sage->x - cam;
    if (sx > -8 && sx < LARGEUR_ECRAN) {
      ecran.drawRect(sx, PLAFOND, 8, SOL_Y - 8 - PLAFOND, SSD1306_WHITE);
      for (int yy = PLAFOND + 4; yy < SOL_Y - 8; yy += 4) {
        ecran.drawFastHLine(sx, yy, 8, SSD1306_WHITE);
      }
      ecran.drawBitmap(sx, SOL_Y - 8, SAGE, 8, 8, SSD1306_WHITE);
    }
  }

  if (tuyauActif) {
    int sx = tuyauX - cam;
    if (sx > -TUYAU_L && sx < LARGEUR_ECRAN) {
      ecran.drawBitmap(sx, SOL_Y - TUYAU_H, TUYAU, TUYAU_L, TUYAU_H, SSD1306_WHITE);
    }
  }

  const unsigned char* imgPiece = ((frame / 8) % 2) ? PIECE_A : PIECE_B;
  for (int i = 0; i < monde->nbPieces; i++) {
    if (piecePrise[i]) continue;
    int sx = monde->piecesX[i] - cam;
    if (sx > -8 && sx < LARGEUR_ECRAN) {
      ecran.drawBitmap(sx, monde->piecesY[i], imgPiece, 8, 8, SSD1306_WHITE);
    }
  }

  for (int i = 0; i < MAX_OISEAUX; i++) {
    const Oiseau &o = oiseaux[i];
    if (!o.actif) continue;
    int sx = (int)o.x - cam;
    if (sx > -8 && sx < LARGEUR_ECRAN) {
      bool ailesHaut = (o.type == 1) ? ((frame / 2) % 2) : ((frame / 8) % 2);
      ecran.drawBitmap(sx, (int)o.y, ailesHaut ? OISEAU_HAUT : OISEAU_BAS, 8, 8, SSD1306_WHITE);
    }
  }

  int fx = monde->flagX - cam;
  if (fx > -8 && fx < LARGEUR_ECRAN) {
    ecran.drawBitmap(fx, SOL_Y - 16, DRAPEAU, 8, 16, SSD1306_WHITE);
  }

  ecran.drawBitmap((int)x - cam, (int)y, SPRITES[image], 8, 8, SSD1306_WHITE);

  if (etat == PAUSE) {
    ecran.fillRect(0, 20, 128, 40, SSD1306_BLACK);
    ecran.setTextSize(2);
    ecran.setCursor(34, 24);
    ecran.print("PAUSE");
    ecran.setTextSize(1);
    ecran.setCursor(13, 48);
    ecran.print("echap = reprendre");
  } else if (etat == GAME_OVER || etat == VICTOIRE) {
    ecran.fillRect(0, 20, 128, 40, SSD1306_BLACK);
    ecran.setTextSize(2);
    if (etat == GAME_OVER) {
      ecran.setCursor(10, 24);
      ecran.print("GAME OVER");
    } else {
      ecran.setCursor(8, 24);
      ecran.print("VICTOIRE!");
    }
    ecran.setTextSize(1);
    if (etat == VICTOIRE && monde->nbPieces > 0) {
      ecran.setCursor(34, 40);
      ecran.print("pieces ");
      ecran.print(nbPrises);
      ecran.print("/");
      ecran.print(monde->nbPieces);
    }
    ecran.setCursor(14, 50);
    ecran.print("haut = rejouer");
  }
  ecran.display();
}