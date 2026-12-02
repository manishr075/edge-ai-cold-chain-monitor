#ifndef NEPAL_REPLAY_DATASET_H
#define NEPAL_REPLAY_DATASET_H

#include <stdint.h>

/*
  Unmodified Real Field Cold-Chain Excursion Dataset (Nepal)
  ----------------------------------------------------------
  Source : A. Sibole, S. Diesburg, and S. Kumar (2021),
           "Long-range freeze-preventive vaccine carriers in Nepal: thermal data,"
           Mendeley Data v1, DOI: 10.17632/j277dvs69g.1
  Paper  : S. Kumar et al. (2022), Vaccine: X, vol. 10, p. 100146
  Logger : LogTag TRIX-8 (WHO PQS E006), 10-minute sampling interval
  File   : 1000821007HA3D (Harinagara / Madhyarasi health post, Sunsari District)
  Window : 2019-05-04 13:38:58 to 18:28:58 (30 consecutive readings = 5 hours)
  Rows   : 586 to 615 (4.2 C -> 9.7 C; crosses 8.0 C WHO limit at row 608 / 17:18:58)
*/

struct NepalLogTagSample {
  uint16_t sourceRow;
  const char* timestamp;
  float tempC;
};

static const NepalLogTagSample NEPAL_REPLAY_DATA[] = {
  {586, "2019-05-04 13:38:58", 4.2f},
  {587, "2019-05-04 13:48:58", 4.4f},
  {588, "2019-05-04 13:58:58", 4.4f},
  {589, "2019-05-04 14:08:58", 4.6f},
  {590, "2019-05-04 14:18:58", 4.7f},
  {591, "2019-05-04 14:28:58", 4.7f},
  {592, "2019-05-04 14:38:58", 4.9f},
  {593, "2019-05-04 14:48:58", 4.9f},
  {594, "2019-05-04 14:58:58", 5.0f},
  {595, "2019-05-04 15:08:58", 5.1f},
  {596, "2019-05-04 15:18:58", 5.2f},
  {597, "2019-05-04 15:28:58", 5.3f},
  {598, "2019-05-04 15:38:58", 5.4f},
  {599, "2019-05-04 15:48:58", 5.5f},
  {600, "2019-05-04 15:58:58", 5.7f},
  {601, "2019-05-04 16:08:58", 5.8f},
  {602, "2019-05-04 16:18:58", 6.0f},
  {603, "2019-05-04 16:28:58", 6.2f},
  {604, "2019-05-04 16:38:58", 6.5f},
  {605, "2019-05-04 16:48:58", 6.9f},
  {606, "2019-05-04 16:58:58", 7.3f},
  {607, "2019-05-04 17:08:58", 7.7f},
  {608, "2019-05-04 17:18:58", 8.2f},
  {609, "2019-05-04 17:28:58", 8.5f},
  {610, "2019-05-04 17:38:58", 8.8f},
  {611, "2019-05-04 17:48:58", 9.0f},
  {612, "2019-05-04 17:58:58", 9.2f},
  {613, "2019-05-04 18:08:58", 9.4f},
  {614, "2019-05-04 18:18:58", 9.5f},
  {615, "2019-05-04 18:28:58", 9.7f}
};

static const uint16_t NEPAL_SAMPLE_COUNT =
  sizeof(NEPAL_REPLAY_DATA) / sizeof(NEPAL_REPLAY_DATA[0]);

#endif  // NEPAL_REPLAY_DATASET_H
