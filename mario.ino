#define SIMULATION 1

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#if !SIMULATION
#include <WiFi.h>
#endif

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

const int MAX_OISEAUX = 4;
const int FRAMES_ENTRE_OISEAUX = 150;

const unsigned char PROGMEM stickman_fix[] = {0x3C,0x24,0x3C,0x18,0x5A,0x18,0x24,0x42};
const unsigned char PROGMEM stickman_marche[]   = {0x3C,0x24,0x3C,0x18,0x3A,0x18,0x28,0x48};
const unsigned char PROGMEM stickman_saut[]     = {0x3C,0x24,0x3C,0x7E,0x18,0x24,0x42,0x81};
const unsigned char* const SPRITES[3] = {stickman_fix, stickman_marche, stickman_saut};

const unsigned char PROGMEM CACTUS[] = {0x18,0x18,0x58,0x5A,0x5A,0x7E,0x18,0x18};
const int CACTUS_X[] = {70, 114, 158, 202, 246, 290, 334};
const int NB_CACTUS = sizeof(CACTUS_X) / sizeof(CACTUS_X[0]);

const unsigned char PROGMEM OISEAU_HAUT[] = {0x81,0xC3,0x66,0x3C,0x3C,0x18,0x00,0x00};
const unsigned char PROGMEM OISEAU_BAS[]  = {0x00,0x18,0x3C,0x7E,0xE7,0xC3,0x81,0x00};

const unsigned char PROGMEM DRAPEAU[] = {
  0x7C,0x7E,0x7C,0x78,0x70,0x40,0x40,0x40,
  0x40,0x40,0x40,0x40,0x40,0x40,0x40,0xE0
};
const int FLAG_X = 368;

enum Etat { JEU, PAUSE, GAME_OVER, VICTOIRE };
Etat etat = JEU;
int vies = 3;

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

Adafruit_SSD1306 ecran(128, 64, &Wire, -1, 400000UL, 400000UL);

void majCamera() {
  cam = constrain((int)x - DECALAGE_CAMERA, 0, CAMERA_MAX);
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
  if (++compteurOiseau >= FRAMES_ENTRE_OISEAUX) {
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
}

void nouvellePartie() {
  vies = 3;
  replacer();
  etat = JEU;
}

void perdreVie() {
  vies--;
  if (vies <= 0) etat = GAME_OVER;
  else replacer();
}

bool touche(float ax, float ay, float bx, float by) {
  return ax + 1 < bx + 7 && ax + 7 > bx + 1 && ay + 1 < by + 7 && ay + 7 > by + 1;
}

void verifierCollisions() {
  for (int i = 0; i < NB_CACTUS; i++) {
    if (touche(x, y, CACTUS_X[i], SOL_Y - 8)) {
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
  if (x + 8 >= FLAG_X + 2) etat = VICTOIRE;
}

void traiterLettre(char c) {
  switch (c) {
    case 'G': gauche = true;  break;
    case 'g': gauche = false; break;
    case 'D': droite = true;  break;
    case 'd': droite = false; break;
    case 'S':
      if (etat == JEU) sautDemande = true;
      else if (etat != PAUSE) nouvellePartie();
      break;
    case 'P':
      if (etat == JEU) etat = PAUSE;
      else if (etat == PAUSE) etat = JEU;
      break;
  }
}

#if SIMULATION

const int PIN_GAUCHE = 4, PIN_DROITE = 5, PIN_SAUT = 6, PIN_PAUSE = 7;
bool etatG = false, etatD = false, etatS = false, etatP = false;

void lireEntrees() {
  while (Serial.available()) traiterLettre((char)Serial.read());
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

#else

const char* AP_SSID = "ESPYann";
WiFiServer serveur(5000);
WiFiClient client;
bool aUnClient = false;

void lireEntrees() {
  bool connecte = client && client.connected();
  if (!connecte) {
    if (aUnClient) {
      aUnClient = false;
      client.stop();
      gauche = droite = sautDemande = false;
    }
    WiFiClient nouveau = serveur.available();
    if (nouveau) {
      client = nouveau;
      client.setNoDelay(true);
      aUnClient = true;
      client.println("MARIO pret");
    }
    return;
  }
  while (client.available()) traiterLettre((char)client.read());
}

#endif

void moteur() {
  vx = 0;
  if (gauche) vx -= VIT_MARCHE;
  if (droite) vx += VIT_MARCHE;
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

void dessiner() {
  ecran.clearDisplay();
  ecran.setTextSize(1);
  ecran.setCursor(2, 4);
  ecran.print(vies);
  ecran.print(vies > 1 ? " vies" : " vie");

  ecran.drawFastHLine(0, SOL_Y, LARGEUR_ECRAN, SSD1306_WHITE);
  for (int sx = (16 - cam % 16) % 16; sx < LARGEUR_ECRAN; sx += 16) {
    ecran.drawFastHLine(sx, SOL_Y + 3, 3, SSD1306_WHITE);
  }

  for (int i = 0; i < NB_CACTUS; i++) {
    int sx = CACTUS_X[i] - cam;
    if (sx > -8 && sx < LARGEUR_ECRAN) {
      ecran.drawBitmap(sx, SOL_Y - 8, CACTUS, 8, 8, SSD1306_WHITE);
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

  int fx = FLAG_X - cam;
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
  } else if (etat != JEU) {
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
    ecran.setCursor(14, 48);
    ecran.print("haut = rejouer");
  }
  ecran.display();
}

void setup() {
  Wire.begin(15, 18);
  ecran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  ecran.setTextColor(SSD1306_WHITE);
#if SIMULATION
  Serial.begin(115200);
  pinMode(PIN_GAUCHE, INPUT_PULLUP);
  pinMode(PIN_DROITE, INPUT_PULLUP);
  pinMode(PIN_SAUT, INPUT_PULLUP);
  pinMode(PIN_PAUSE, INPUT_PULLUP);
#else
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  serveur.begin();
#endif
}

void loop() {
  if (millis() < prochaine) return;
  prochaine = millis() + PERIODE_FRAME;
  lireEntrees();
  if (etat == JEU) {
    frame++;
    moteur();
    majOiseaux();
    verifierCollisions();
  }
  dessiner();
}