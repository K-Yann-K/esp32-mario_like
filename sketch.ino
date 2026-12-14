#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

struct Sage {
  int x;
  const char* const* lignes;
  int nbLignes;
  const char* const* reponses;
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
};

enum Etat { JEU, PAUSE, TRANSITION, ENIGME, GAME_OVER, VICTOIRE };

const int PIN_GAUCHE = 4, PIN_DROITE = 5, PIN_SAUT = 6, PIN_PAUSE = 7;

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
const int FRAMES_TRANSITION = 60;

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

const int M1_CACTUS[] = {70, 114, 158, 202, 246, 290, 334};

const Monde MONDE_1 = {
  384,
  M1_CACTUS, sizeof(M1_CACTUS) / sizeof(M1_CACTUS[0]),
  nullptr, nullptr, nullptr, 0,
  nullptr, nullptr, 0,
  150,
  true,
  368,
  nullptr
};

const int M2_CACTUS[]   = {70, 112, 166, 214, 270, 318, 372, 420, 462};
const int M2_PLAT_X[]   = {128, 180, 198, 292, 340, 358, 436, 454};
const int M2_PLAT_Y[]   = { 44,  44,  32,  44,  44,  32,  44,  32};
const int M2_PLAT_L[]   = { 16,  16,  16,  16,  16,  16,  16,  16};
const int M2_PIECES_X[] = {92, 132, 202, 240, 270, 296, 362, 395, 440, 458};
const int M2_PIECES_Y[] = {48,  36,  24,  48,  31,  36,  24,  48,  36,  24};

const Monde MONDE_2 = {
  512,
  M2_CACTUS, sizeof(M2_CACTUS) / sizeof(M2_CACTUS[0]),
  M2_PLAT_X, M2_PLAT_Y, M2_PLAT_L, sizeof(M2_PLAT_X) / sizeof(M2_PLAT_X[0]),
  M2_PIECES_X, M2_PIECES_Y, sizeof(M2_PIECES_X) / sizeof(M2_PIECES_X[0]),
  120,
  false,
  496,
  nullptr
};

const int M3_CACTUS[] = {70, 114, 158, 246, 290, 334};

const char* const M3_ENIGME[] = {
  "Lorsqu'on me connait,",
  "on veut me partager.",
  "Mais des lors, je ne",
  "suis plus. Qui",
  "suis-je ?"
};
const char* const M3_REPONSES[] = {"secret", "un secret"};

const Sage M3_SAGE = {
  200,
  M3_ENIGME, sizeof(M3_ENIGME) / sizeof(M3_ENIGME[0]),
  M3_REPONSES, sizeof(M3_REPONSES) / sizeof(M3_REPONSES[0])
};

const Monde MONDE_3 = {
  384,
  M3_CACTUS, sizeof(M3_CACTUS) / sizeof(M3_CACTUS[0]),
  nullptr, nullptr, nullptr, 0,
  nullptr, nullptr, 0,
  150,
  true,
  368,
  &M3_SAGE
};

const Monde* const mondes[NB_NIVEAUX] = {&MONDE_1, &MONDE_2, &MONDE_3};
const Monde* monde = &MONDE_1;

Etat etat = JEU;
int vies = 3;
int niveau = 1;
int compteurTransition = 0;

bool piecePrise[MAX_PIECES];
int nbPrises = 0;

bool sageVaincu = false;
char saisie[MAX_SAISIE + 1] = "";
int nbSaisie = 0;

struct Oiseau {
  float x, y, vx, phase;
  uint8_t type;
  bool actif;
};
Oiseau oiseaux[MAX_OISEAUX];
uint16_t compteurOiseau = 0;
uint8_t typeSuivant = 1;

float x = 10, y = SOL_Y - 8, vx = 0, vy = 0;
int cam = 0;
uint8_t image = 0;
bool gauche = false, droite = false, sautDemande = false, auSol = true;
uint32_t frame = 0, prochaine = 0;
bool etatG = false, etatD = false, etatS = false, etatP = false;

Adafruit_SSD1306 ecran(128, 64, &Wire, -1, 400000UL, 400000UL);

void majCamera() {
  cam = constrain((int)x - DECALAGE_CAMERA, 0, monde->largeur - LARGEUR_ECRAN);
}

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
    o.type = monde->oiseauRapide ? typeSuivant : 2;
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

void replacer() {
  x = 10; y = SOL_Y - 8; vx = 0; vy = 0;
  auSol = true;
  sautDemande = false;
  majCamera();
  viderOiseaux();
  for (int i = 0; i < MAX_PIECES; i++) piecePrise[i] = false;
  nbPrises = 0;
  sageVaincu = false;
  nbSaisie = 0;
  saisie[0] = 0;
}

void chargerNiveau(int n) {
  niveau = n;
  monde = mondes[n - 1];
  replacer();
}

void nouvellePartie() {
  vies = 3;
  chargerNiveau(1);
  etat = JEU;
}

void perdreVie() {
  vies--;
  if (vies <= 0) etat = GAME_OVER;
  else replacer();
}

bool reponseJuste() {
  int debut = 0;
  int fin = nbSaisie;
  while (debut < fin && saisie[debut] == ' ') debut++;
  while (fin > debut && saisie[fin - 1] == ' ') fin--;
  for (int i = 0; i < monde->sage->nbReponses; i++) {
    const char* r = monde->sage->reponses[i];
    if ((int)strlen(r) == fin - debut && strncmp(saisie + debut, r, fin - debut) == 0) {
      return true;
    }
  }
  return false;
}

void entrerEnigme() {
  etat = ENIGME;
  nbSaisie = 0;
  saisie[0] = 0;
  gauche = droite = sautDemande = false;
  Serial.println("DEVINETTE : tape ta reponse puis Entree (ou bouton saut)");
}

void validerReponse() {
  if (reponseJuste()) {
    sageVaincu = true;
    etat = JEU;
    Serial.println("Bonne reponse !");
  } else {
    Serial.println("Mauvaise reponse : -1 vie");
    perdreVie();
    if (etat == ENIGME) etat = JEU;
  }
}

void traiterTexte(char c) {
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
  for (int i = 0; i < monde->nbPieces; i++) {
    if (!piecePrise[i] && touche(x, y, monde->piecesX[i], monde->piecesY[i])) {
      piecePrise[i] = true;
      nbPrises++;
    }
  }
  if (x + 8 >= monde->flagX + 2) {
    if (niveau < NB_NIVEAUX) {
      chargerNiveau(niveau + 1);
      etat = TRANSITION;
      compteurTransition = FRAMES_TRANSITION;
    } else {
      etat = VICTOIRE;
    }
  }
}

void traiterLettre(char c) {
  switch (c) {
    case 'G': gauche = true;  break;
    case 'g': gauche = false; break;
    case 'D': droite = true;  break;
    case 'd': droite = false; break;
    case 'S':
      if (etat == JEU) sautDemande = true;
      else if (etat == ENIGME) validerReponse();
      else if (etat == GAME_OVER || etat == VICTOIRE) nouvellePartie();
      break;
    case 'P':
      if (etat == JEU) etat = PAUSE;
      else if (etat == PAUSE) etat = JEU;
      break;
  }
}

void lireEntrees() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (etat == ENIGME) traiterTexte(c);
    else traiterLettre(c);
  }
  bool g = digitalRead(PIN_GAUCHE) == LOW;
  bool d = digitalRead(PIN_DROITE) == LOW;
  bool s = digitalRead(PIN_SAUT) == LOW;
  bool p = digitalRead(PIN_PAUSE) == LOW;
  if (g != etatG) { etatG = g; traiterLettre(g ? 'G' : 'g'); }
  if (d != etatD) { etatD = d; traiterLettre(d ? 'D' : 'd'); }
  if (s && !etatS) traiterLettre('S');
  if (p && !etatP) traiterLettre('P');
  etatS = s;
  etatP = p;
}

void moteur() {
  vx = 0;
  if (gauche) vx -= VIT_MARCHE;
  if (droite) vx += VIT_MARCHE;
  x = constrain(x + vx, 0, monde->largeur - 8);
  majCamera();

  if (sautDemande && auSol) { vy = VIT_SAUT; auSol = false; }
  sautDemande = false;

  float basAvant = y + 8;
  vy = min(vy + GRAVITE, VIT_CHUTE_MAX);
  y += vy;

  if (y >= SOL_Y - 8) { y = SOL_Y - 8; vy = 0; auSol = true; }
  else auSol = false;

  if (!auSol && vy >= 0) {
    for (int i = 0; i < monde->nbPlat; i++) {
      float haut = monde->platY[i];
      if (x + 7 > monde->platX[i] && x + 1 < monde->platX[i] + monde->platL[i]
          && basAvant <= haut && y + 8 >= haut) {
        y = haut - 8;
        vy = 0;
        auSol = true;
        break;
      }
    }
  }

  if (y < PLAFOND) { y = PLAFOND; vy = max(vy, 0.0f); }

  if (!auSol) image = 2;
  else if (vx != 0) image = ((frame / 6) % 2) ? 0 : 1;
  else image = 0;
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
    ecran.setCursor(22, 22);
    ecran.print("MONDE ");
    ecran.print(niveau);
    ecran.setTextSize(1);
    if (monde->nbPieces > 0) {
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
  ecran.print("M");
  ecran.print(niveau);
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
    ecran.print("bouton pause");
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
    ecran.print("saut = rejouer");
  }
  ecran.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(15, 18);
  ecran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  ecran.setTextColor(SSD1306_WHITE);
  pinMode(PIN_GAUCHE, INPUT_PULLUP);
  pinMode(PIN_DROITE, INPUT_PULLUP);
  pinMode(PIN_SAUT, INPUT_PULLUP);
  pinMode(PIN_PAUSE, INPUT_PULLUP);
  chargerNiveau(1);
}

void loop() {
  if (millis() < prochaine) return;
  prochaine = millis() + PERIODE_FRAME;
  lireEntrees();
  if (etat == TRANSITION) {
    if (--compteurTransition <= 0) etat = JEU;
  } else if (etat == JEU) {
    frame++;
    moteur();
    majOiseaux();
    verifierCollisions();
  }
  dessiner();
}