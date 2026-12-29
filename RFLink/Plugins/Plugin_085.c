#ifdef PLUGIN_TX_085

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "../4_Display.h"
#include "../EverBlu/cc1101.h"
#include "../EverBlu/everblu_meters.h"

// Uncomment to enable serial diagnostics for the EverBlu pairing scan.
#define EVERBLU_PAIR_DEBUG

#define EVERBLU_PLUGIN_ID 085
#define PLUGIN_DESC_085 PSTR("EverBlu")

static bool EverBluTokenIsHexId(const char *id)
{
  if (strlen(id) != 6)
    return false;
  for (uint8_t i = 0; i < 6; ++i)
    if (!((id[i] >= '0' && id[i] <= '9') ||
          (id[i] >= 'A' && id[i] <= 'F') ||
          (id[i] >= 'a' && id[i] <= 'f')))
      return false;
  return true;
}

static bool EverBluParseCommand(char *input, char *fields[6])
{
  const size_t length = strlen(input);
  if (length < 8 || input[length - 1] != ';')
    return false;
  uint8_t count = 0;
  fields[count++] = input;
  for (size_t i = 0; i < length; ++i)
  {
    if (input[i] == ';')
    {
      input[i] = '\0';
      if (i == length - 1)
        break;
      if (count >= 6 || input[i + 1] == '\0')
        return false;
      fields[count++] = input + i + 1;
    }
  }
  return count == 6 && fields[0][0] && fields[1][0] &&
         fields[2][0] && fields[3][0] && fields[4][0] && fields[5][0];
}

static void EverBluAppendMeter(const char *id, const tmeter_data &meter)
{
  display_Header();
  display_Name(PSTR("EverBlu"));
  display_IDc(id);
  display_SWITCHc("2");
  char liters[11];
  snprintf(liters, sizeof(liters), "%lu", (unsigned long)meter.liters);
  display_BUFFER(";METER=");
  display_BUFFER(liters);
  display_BAT(meter.battery_left > 6);
  display_Footer();
}

static void EverBluAppendCommandResult(const char *id, const char *switchCode,
                                       const char *command)
{
  display_Header();
  display_Name(PSTR("EverBlu"));
  display_IDc(id);
  display_SWITCHc(switchCode);
  display_BUFFER(";CMD=");
  display_BUFFER(command);
  display_Footer();
}

boolean PluginTX_085(byte function, char *string)
{
  (void)function;
  if (!string)
    return false;
  char *fields[6];
  if (!EverBluParseCommand(string, fields) ||
      strcmp(fields[0], "10") != 0 ||
      strlen(fields[1]) != 2 ||
      strcmp(fields[2], "EverBlu") != 0 ||
      !EverBluTokenIsHexId(fields[3]) ||
      (strcmp(fields[4], "1") != 0 && strcmp(fields[4], "2") != 0))
    return false;
  if (fields[1][0] < '0' || fields[1][0] > '9' ||
      fields[1][1] < '0' || fields[1][1] > '9')
    return false;

  if (strcmp(fields[5], "ON") == 0)
  {
    if (strcmp(fields[4], "1") == 0)
    {
      uint16_t storedIndex;
      const float frequency = everblu_get_frequency_index(storedIndex)
                                  ? everblu_frequency_for_index(storedIndex)
                                  : EVERBLU_DEFAULT_FREQUENCY;
      EverBluAppendCommandResult(fields[3], "1",
                                 cc1101_init(frequency) ? "ON" : "OFF");
      return true;
    }
    if (strcmp(fields[4], "2") == 0)
    {
      tmeter_data meter;
      if (get_meter_data(meter) && meter.valid)
        EverBluAppendMeter(fields[3], meter);
      else
        EverBluAppendCommandResult(fields[3], "2", "OFF");
      return true;
    }
  }

  if (strcmp(fields[4], "1") == 0 && strcmp(fields[5], "PAIR") == 0)
  {
#ifdef EVERBLU_PAIR_DEBUG
    Serial.println(F("[EverBlu PAIR] Initializing CC1101"));
#endif
    if (!cc1101_init(EVERBLU_FREQUENCY_FIRST))
    {
#ifdef EVERBLU_PAIR_DEBUG
      Serial.println(F("[EverBlu PAIR] CC1101 initialization failed"));
#endif
      EverBluAppendCommandResult(fields[3], "1", "OFF");
      return true;
    }
#ifdef EVERBLU_PAIR_DEBUG
    Serial.print(F("[EverBlu PAIR] Scanning "));
    Serial.print(EVERBLU_FREQUENCY_COUNT);
    Serial.println(F(" frequencies"));
#endif
    tmeter_data meter;
    for (uint16_t index = 0; index < EVERBLU_FREQUENCY_COUNT; ++index)
    {
#ifdef EVERBLU_PAIR_DEBUG
      if (index == 0 || (index + 1) % 10 == 0)
      {
        Serial.print(F("[EverBlu PAIR] Scan position "));
        Serial.print(index + 1);
        Serial.print('/');
        Serial.println(EVERBLU_FREQUENCY_COUNT);
      }
#endif
      if (get_meter_data_at(everblu_frequency_for_index(index), meter) &&
          meter.valid)
      {
        if (!everblu_save_frequency_index(index))
        {
#ifdef EVERBLU_PAIR_DEBUG
          Serial.println(F("[EverBlu PAIR] Failed to save frequency"));
#endif
          EverBluAppendCommandResult(fields[3], "1", "OFF");
          return true;
        }
#ifdef EVERBLU_PAIR_DEBUG
        Serial.print(F("[EverBlu PAIR] Meter found at scan position "));
        Serial.println(index + 1);
#endif
        display_Header();
        display_Name(PSTR("OK"));
        display_Footer();
        return true;
      }
    }
#ifdef EVERBLU_PAIR_DEBUG
    Serial.println(F("[EverBlu PAIR] No meter found"));
#endif
    EverBluAppendCommandResult(fields[3], "1", "OFF");
    return true;
  }

  return false;
}

#endif
