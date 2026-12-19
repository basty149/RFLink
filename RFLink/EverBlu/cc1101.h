#ifndef EVERBLU_CC1101_H
#define EVERBLU_CC1101_H

#include <Arduino.h>

struct tmeter_data
{
  uint32_t liters;
  uint8_t reads_counter;
  uint8_t battery_left;
  uint8_t time_start;
  uint8_t time_end;
  bool valid;
};

bool cc1101_init(float freq);
bool echo_cc1101_version(void);
void setMHZ(float mhz);
bool get_meter_data(tmeter_data &data);
bool get_meter_data_at(float mhz, tmeter_data &data);
bool everblu_get_frequency_index(uint16_t &index);
void everblu_save_frequency_index(uint16_t index);
float everblu_frequency_for_index(uint16_t index);

#endif
