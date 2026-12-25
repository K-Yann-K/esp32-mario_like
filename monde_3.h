#pragma once

const int M3_CACTUS[] = {70, 114, 158, 246, 290, 334};

const char* const M3_ENIGME[] = {
  "Qu'est-ce qui a des",
  "dents, mais ne mord",
  "jamais ?"
};

const Reponse M3_REPONSES[] = {
  {"peigne",    ISSUE_BONNE},
  {"un peigne", ISSUE_BONNE},
  {"rateau",    ISSUE_TUYAU},
  {"un rateau", ISSUE_TUYAU},
  {"scie",      ISSUE_TUYAU},
  {"une scie",  ISSUE_TUYAU}
};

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