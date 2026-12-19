#include "utils.h"
#include <string.h>

uint16_t crc_kermit(const uint8_t *input, size_t length)
{
  uint16_t crc = 0;
  for (size_t i = 0; i < length; ++i)
  {
    crc ^= input[i];
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc & 1) ? (crc >> 1) ^ 0x8408 : crc >> 1;
  }
  return (crc << 8) | (crc >> 8);
}

int encode2serial_1_3(const uint8_t *input, uint8_t inputLength,
                      uint8_t *output, size_t outputCapacity)
{
  const size_t totalBits = (size_t)inputLength * 12 - (inputLength ? 3 : 0);
  const size_t outputBytes = (totalBits + 7) / 8 + 1;
  if (outputCapacity < outputBytes)
    return 0;
  memset(output, 0xFF, outputCapacity);
  size_t position = 0;
  for (size_t i = 0; i < (size_t)inputLength * 8; ++i)
  {
    if (i && (i % 8) == 0)
      position += 3;
    if ((i % 8) == 0)
    {
      output[position / 8] &= (uint8_t)~(1U << (7 - (position % 8)));
      ++position;
    }
    const uint8_t bit = (input[i / 8] >> (i % 8)) & 1;
    const size_t byte = position / 8;
    const uint8_t mask = (uint8_t)(1U << (7 - (position % 8)));
    if (bit)
      output[byte] |= mask;
    else
      output[byte] &= (uint8_t)~mask;
    ++position;
  }
  while (position % 8)
  {
    output[position / 8] |= (uint8_t)(1U << (7 - (position % 8)));
    ++position;
  }
  return (int)(position / 8 + 1);
}

int make_radian_master_request(uint8_t *output, size_t outputCapacity,
                               uint8_t year, uint32_t serial)
{
  static const uint8_t sync[] = {0x50, 0, 0, 0, 3, 0xFF, 0xFF, 0xFF, 0xFF};
  uint8_t frame[] = {0x13,0x10,0x00,0x45,0xFF,0xFF,0xFF,0xFF,0x00,0x45,
                     0x20,0x0A,0x50,0x14,0x00,0x0A,0x40,0xFF,0xFF};
  if (outputCapacity < sizeof(sync) + 40)
    return 0;
  frame[4] = year;
  frame[5] = (uint8_t)(serial >> 16);
  frame[6] = (uint8_t)(serial >> 8);
  frame[7] = (uint8_t)serial;
  const uint16_t crc = crc_kermit(frame, sizeof(frame) - 2);
  frame[sizeof(frame) - 2] = (uint8_t)(crc >> 8);
  frame[sizeof(frame) - 1] = (uint8_t)crc;
  memcpy(output, sync, sizeof(sync));
  const int encoded = encode2serial_1_3(frame, sizeof(frame),
                                         output + sizeof(sync),
                                         outputCapacity - sizeof(sync));
  return encoded ? (int)sizeof(sync) + encoded : 0;
}

uint8_t decode_4bitpbit_serial(const uint8_t *input, size_t inputLength,
                               uint8_t *output, size_t outputCapacity)
{
  size_t outBits = 0;
  uint8_t outBytes = 0;
  uint16_t run = 0;
  uint8_t polarity = inputLength ? (input[0] & 0x80) : 0;
  int8_t pending = 0;
  if (!inputLength || !outputCapacity)
    return 0;
  memset(output, 0, outputCapacity);
  for (size_t i = 0; i < inputLength; ++i)
  {
    uint8_t current = input[i];
    for (uint8_t j = 0; j < 8; ++j, current <<= 1)
    {
      if ((current & 0x80) == polarity)
        ++run;
      else if (run == 1)
      {
        polarity = current & 0x80;
        run = (uint16_t)(pending + 1);
      }
      else
      {
        pending = (int8_t)run;
        const uint8_t decoded = (uint8_t)((run + 2) / 4);
        pending -= (int8_t)(decoded * 4);
        for (uint8_t k = 0; k < decoded; ++k)
        {
          if (outBits < 8)
          {
            if (outBytes >= outputCapacity)
              return 0;
            output[outBytes] >>= 1;
            output[outBytes] |= polarity;
          }
          ++outBits;
          if ((outBits == 10 && !polarity) ||
              (outBits >= 11 && !polarity))
          {
            if (outBits == 10)
              return 0;
            outBits = 0;
            if (++outBytes >= outputCapacity)
              return outBytes;
          }
        }
        polarity = current & 0x80;
        run = 1;
      }
    }
  }
  return outBytes;
}
