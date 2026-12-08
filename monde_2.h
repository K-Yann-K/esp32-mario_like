#pragma once

const int M2_CACTUS[]   = {64, 104, 144, 190, 226, 272, 308, 344};
const int M2_PIECES_X[] = {96, 104, 112, 126, 182, 190, 198, 254, 330};
const int M2_PIECES_Y[] = {38,  31,  38,  48,  38,  31,  38,  48,  48};

const Monde MONDE_2 = {
  M2_CACTUS, sizeof(M2_CACTUS) / sizeof(M2_CACTUS[0]),
  M2_PIECES_X, M2_PIECES_Y, sizeof(M2_PIECES_X) / sizeof(M2_PIECES_X[0]),
  120,
  368
};