// *******************************************************************
// *  Plugin-084: FANJU Temperature and Humidity Sensor              *
// *******************************************************************
// *  This plugin decodes the signals from FANJU temperature and     *
// *  humidity sensors operating at 433 MHz.                         *
// *                                                                 *
// *  Author: Sébastien LANGE                                              *
// *  Date: 2025-01-05                                               *
// *                                                                 *
// *  License: This code is released under the GNU General Public    *
// *  License v3.0.                                                  *
// *                                                                 *
// *  This code was inspired by the implementation found at:         *
// *  https://github.com/dgomes/homeGW/blob/master/fanju.cpp         *
// *                                                                 *
// *******************************************************************
// *  Technical Details:                                             *
// *  - Protocol: FANJU                                              *
// *  - Pulse count: 82                                              *
// *  - Pulse timing:                                                *
// *    - FANJU_START: 812 / RAWSIGNAL_SAMPLE_RATE                   *
// *    - FANJU_VALUE: 2048 / RAWSIGNAL_SAMPLE_RATE                  *
// *******************************************************************

#define FANJU_PLUGIN_ID 084
#define PLUGIN_DESC_084 PSTR("FANJU")
#define FANJU_PULSECOUNT 82
#define FANJU_DATA_BITS 40
#define FANJU_DATA_BYTES ((FANJU_DATA_BITS + 7) / 8)

#define FANJU_START 812 / RAWSIGNAL_SAMPLE_RATE
#define FANJU_VALUE 2048 / RAWSIGNAL_SAMPLE_RATE

#ifdef PLUGIN_084
#include "../4_Display.h"

static inline uint8_t fanjuReadBit(const uint8_t *bitArray, uint8_t index)
{
   return (bitArray[index >> 3] >> (index & 0x07)) & 0x01;
}

static uint8_t binToDecRev(const uint8_t *bitArray, uint8_t start, uint8_t end)
{
   uint8_t value = 0;
   for (uint8_t i = start; i <= end; i++) {
      value = (value << 1) | fanjuReadBit(bitArray, i);
   }
   return value;
}

static bool ChkSum(const uint8_t *bitArray)
{
   uint8_t mask = 0xc;
   uint8_t bit;
   uint8_t csum = 0;
   const uint8_t chkSum = binToDecRev(bitArray, 8, 11);

   // verify checksum
   for (uint8_t i = 0; i < 36; i++) {
      // Move bits 36-39 into the checksum stream after bits 0-7.
      const uint8_t source = i < 8 ? i : (i < 12 ? i + 28 : i);
      bit = mask & 0x1;
      mask >>= 1;
      if (bit == 0x1) {
         mask ^= 0x9;
      }
      if (fanjuReadBit(bitArray, source) == 1) {
         csum ^= mask;
      }
   }

   return csum == chkSum;
}

boolean Plugin_084(byte function, char *string)
{
#ifdef PLUGIN_084_DEBUG
   char dbuffer[64];
#endif

   if (RawSignal.Number != FANJU_PULSECOUNT) {
      return false;
   }

   // Decode FANJU protocol
   uint8_t bitArray[FANJU_DATA_BYTES] = {0};
   uint8_t bitIndex = 0;

   for (int i = 1; i < RawSignal.Number; i += 2) {
      if (RawSignal.Pulses[i] < FANJU_START) {
         if (bitIndex < FANJU_DATA_BITS)
            bitWrite(bitArray[bitIndex >> 3], bitIndex & 0x07,
                     RawSignal.Pulses[i + 1] >= FANJU_VALUE);
         bitIndex++;
      }
   }

   if (bitIndex < FANJU_DATA_BITS)
      return false;

#ifdef PLUGIN_084_DEBUG
   // Print the bit array in groups of 8
   Serial.print(F("Bits: "));
   for (uint8_t i = 0; i < bitIndex && i < FANJU_DATA_BITS; i++) {
      Serial.print((char)('0' + fanjuReadBit(bitArray, i)));
      if ((i + 1) % 8 == 0) {
         Serial.print(F(" "));
      }
   }
   Serial.println();
#endif

   // Convert bitArray to temperature and humidity
   uint8_t id = 0;
   uint8_t channel = 0;
   uint8_t battery;
   int16_t temperature = 0;
   uint8_t humidityTens = 0;
   uint8_t humidityUnits = 0;

   for (uint8_t i = 0; i < 8; i++) {
      id = (id << 1) | fanjuReadBit(bitArray, i);
   }

   for (uint8_t i = 38; i < 40; i++) {
      channel = (channel << 1) | fanjuReadBit(bitArray, i);
   }

   battery = fanjuReadBit(bitArray, 13);

   // Extract the tens place of humidity (bits 28 to 31)
   for (uint8_t i = 28; i < 32; i++) {
      humidityTens = (humidityTens << 1) | fanjuReadBit(bitArray, i);
   }

   // Extract the units place of humidity (bits 32 to 35)
   for (uint8_t i = 32; i < 36; i++) {
      humidityUnits = (humidityUnits << 1) | fanjuReadBit(bitArray, i);
   }

   // Combine tens and units to get the full humidity value
   uint8_t humidity = humidityTens * 10 + humidityUnits;

   for (uint8_t i = 16; i < 28; i++) {
      temperature = (temperature << 1) | fanjuReadBit(bitArray, i);
   }

   // Calculate checksum
   if (!ChkSum(bitArray)) {
      Serial.println(F("Checksum error"));
      return false;
   }

   // Convert temperature and humidity to human-readable format
   // Convert temperature from Fareheit to Celsius
   float tempFarenheit = (temperature - 900) / 10.0;
   float tempCelsius = (tempFarenheit - 32) * 5 / 9;

      // Check temperature range
   if (tempCelsius < -40 || tempCelsius > 90) {
         Serial.println(F("Temperature out of range"));
      return false;
   }

   // Check humidity range
   if (humidity > 100) {
      Serial.println(F("Humidity out of range"));
      return false;
   }

#ifdef PLUGIN_084_DEBUG
   // Print the decoded values
   char floatStr[10]; // float converted to string
   dtostrf(tempCelsius, 8, 1, floatStr);  // 8 char min total width, 6 after decimal
   sprintf_P(dbuffer, PSTR("ID: %d, Channel: %d, Battery: %d, Temperature: %s°C, Humidity: %d%%"), id, channel, battery, floatStr, humidity);
   Serial.println(dbuffer);

   // Debugging: Print raw values
   Serial.print(F("Raw ID value: "));
   Serial.println(id);
   Serial.print(F("Raw Channel value: "));
   Serial.println(channel);
   Serial.print(F("Raw Battery value: "));
   Serial.println(battery);
   Serial.print(F("Raw temperature value: "));
   Serial.println(temperature);
   Serial.print(F("Raw humidity value: "));
   Serial.println(humidity);
#endif

      // ----------------------------------
      // Output
      // ----------------------------------
      display_Header();
      display_Name(PSTR("FANJU"));
      display_IDn(((uint32_t)id << 8) | channel, 4);
      display_TEMP((int)(tempCelsius * 10));
      display_HUM(humidity, HUM_HEX);
      boolean batOK = !battery;
      display_BAT(batOK);
      display_Footer();

   RawSignal.Repeats = true; // suppress repeats of the same RF packet
   RawSignal.Number = 0;

   return true;
}

#endif