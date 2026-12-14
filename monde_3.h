#pragma once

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