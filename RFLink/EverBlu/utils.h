#ifndef EVERBLU_UTILS_H
#define EVERBLU_UTILS_H

#include <Arduino.h>

uint16_t crc_kermit(const uint8_t *input, size_t length);
int encode2serial_1_3(const uint8_t *input, uint8_t inputLength,
                      uint8_t *output, size_t outputCapacity);
int make_radian_master_request(uint8_t *output, size_t outputCapacity,
                               uint8_t year, uint32_t serial);
uint8_t decode_4bitpbit_serial(const uint8_t *input, size_t inputLength,
                               uint8_t *output, size_t outputCapacity);

#endif
