#pragma once

const char* AP_SSID = "ESPYann";
const char* AP_MDP  = "dodadi12";

WiFiServer serveur(5000);
WiFiClient client;
bool aUnClient = false;
bool attendTexte = false;

void traiterLettre(char c);
void traiterTexte(char c);

void demarrerReseau() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_MDP);
  serveur.begin();
}

void envoyerClient(const char* message) {
  if (aUnClient) client.println(message);
}

void lireReseau() {
  bool connecte = client && client.connected();
  if (!connecte) {
    if (aUnClient) {
      aUnClient = false;
      attendTexte = false;
      client.stop();
      gauche = droite = sautDemande = false;
    }
    WiFiClient nouveau = serveur.available();
    if (nouveau) {
      client = nouveau;
      client.setNoDelay(true);
      aUnClient = true;
      client.println("MARIO pret");
      if (etat == ENIGME) client.println("MODE:TEXTE");
    }
    return;
  }
  while (client.available()) {
    char c = (char)client.read();
    if (attendTexte) {
      attendTexte = false;
      traiterTexte(c);
    } else if (c == '~') {
      attendTexte = true;
    } else {
      traiterLettre(c);
    }
  }
}