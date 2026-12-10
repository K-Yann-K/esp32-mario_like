#pragma once

const char* AP_SSID = "ESPYann";
const char* AP_MDP  = "dodadi12";

WiFiServer serveur(5000);
WiFiClient client;
bool aUnClient = false;

void traiterLettre(char c);

void demarrerReseau() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_MDP);
  serveur.begin();
}

void lireReseau() {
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