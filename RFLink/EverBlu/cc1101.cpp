#include "cc1101.h"
#include "everblu_meters.h"
#include "utils.h"
#include "../1_Radio.h"

#include <EEPROM.h>
#include <SPI.h>
#include <string.h>

#if defined(__AVR__)
#include <avr/power.h>
#endif

#define CC_CS_PIN PIN_CC1101_CSN
#define CC_GDO0_PIN PIN_CC1101_GDO0
#define SPI_MASTER_SS_PIN PIN_CC1101_SPI_SS

#define WRITE_SINGLE 0x00
#define WRITE_BURST 0x40
#define READ_SINGLE 0x80
#define READ_BURST 0xC0

#define IOCFG2 0x00
#define IOCFG0 0x02
#define FIFOTHR 0x03
#define SYNC1 0x04
#define SYNC0 0x05
#define PKTLEN 0x06
#define PKTCTRL1 0x07
#define PKTCTRL0 0x08
#define FSCTRL1 0x0B
#define FREQ2 0x0D
#define FREQ1 0x0E
#define FREQ0 0x0F
#define MDMCFG4 0x10
#define MDMCFG3 0x11
#define MDMCFG2 0x12
#define MDMCFG1 0x13
#define MDMCFG0 0x14
#define DEVIATN 0x15
#define MCSM1 0x17
#define MCSM0 0x18
#define FOCCFG 0x19
#define BSCFG 0x1A
#define AGCCTRL2 0x1B
#define AGCCTRL1 0x1C
#define AGCCTRL0 0x1D
#define WORCTRL 0x20
#define FREND1 0x21
#define FSCAL3 0x23
#define FSCAL2 0x24
#define FSCAL1 0x25
#define FSCAL0 0x26
#define TEST2 0x2C
#define TEST1 0x2D
#define TEST0 0x2E

#define SRES 0x30
#define SRX 0x34
#define STX 0x35
#define SIDLE 0x36
#define SFRX 0x3A
#define SFTX 0x3B
#define PARTNUM 0xF0
#define VERSION 0xF1
#define MARCSTATE 0xF5
#define TXBYTES 0xFA
#define RXBYTES 0xFB
#define TXFIFO 0x7F
#define RXFIFO 0xBF

static uint8_t transfer(uint8_t value)
{
  return SPI.transfer(value);
}

static bool selectChip(void)
{
  SPI.beginTransaction(SPISettings(500000, MSBFIRST, SPI_MODE0));
  digitalWrite(CC_CS_PIN, LOW);
  const uint32_t started = micros();
  while (digitalRead(PIN_CC1101_SPI_MISO) == HIGH &&
         (uint32_t)(micros() - started) < 1000)
    ;
  if (digitalRead(PIN_CC1101_SPI_MISO) == HIGH)
  {
    digitalWrite(CC_CS_PIN, HIGH);
    SPI.endTransaction();
    return false;
  }
  return true;
}

static uint8_t strobe(uint8_t command)
{
  if (!selectChip())
    return 0xFF;
  const uint8_t status = transfer(command);
  digitalWrite(CC_CS_PIN, HIGH);
  SPI.endTransaction();
  return status;
}

static uint8_t readReg(uint8_t address)
{
  if (!selectChip())
    return 0xFF;
  transfer(address | READ_SINGLE);
  const uint8_t value = transfer(0);
  digitalWrite(CC_CS_PIN, HIGH);
  SPI.endTransaction();
  return value;
}

static void writeReg(uint8_t address, uint8_t value)
{
  if (!selectChip())
    return;
  transfer(address | WRITE_SINGLE);
  transfer(value);
  digitalWrite(CC_CS_PIN, HIGH);
  SPI.endTransaction();
}

static void writeBurst(uint8_t address, const uint8_t *data, uint8_t length)
{
  if (!selectChip())
    return;
  transfer(address);
  while (length--)
    transfer(*data++);
  digitalWrite(CC_CS_PIN, HIGH);
  SPI.endTransaction();
}

static void readBurst(uint8_t address, uint8_t *data, uint8_t length)
{
  if (!selectChip())
  {
    memset(data, 0, length);
    return;
  }
  transfer(address | READ_BURST);
  while (length--)
    *data++ = transfer(0);
  digitalWrite(CC_CS_PIN, HIGH);
  SPI.endTransaction();
}

static void configureRadio(float freq)
{
  writeReg(IOCFG2, 0x0D);
  writeReg(IOCFG0, 0x06);
  writeReg(FIFOTHR, 0x47);
  writeReg(SYNC1, 0x55);
  writeReg(SYNC0, 0x00);
  writeReg(PKTCTRL1, 0x00);
  writeReg(PKTCTRL0, 0x00);
  writeReg(FSCTRL1, 0x08);
  setMHZ(freq);
  writeReg(MDMCFG4, 0xF6);
  writeReg(MDMCFG3, 0x83);
  writeReg(MDMCFG2, 0x02);
  writeReg(MDMCFG1, 0x00);
  writeReg(MDMCFG0, 0x00);
  writeReg(DEVIATN, 0x15);
  writeReg(MCSM1, 0x00);
  writeReg(MCSM0, 0x18);
  writeReg(FOCCFG, 0x1D);
  writeReg(BSCFG, 0x1C);
  writeReg(AGCCTRL2, 0xC7);
  writeReg(AGCCTRL1, 0x00);
  writeReg(AGCCTRL0, 0xB2);
  writeReg(WORCTRL, 0xFB);
  writeReg(FREND1, 0xB6);
  writeReg(FSCAL3, 0xE9);
  writeReg(FSCAL2, 0x2A);
  writeReg(FSCAL1, 0x00);
  writeReg(FSCAL0, 0x1F);
  writeReg(TEST2, 0x81);
  writeReg(TEST1, 0x35);
  writeReg(TEST0, 0x09);
  const uint8_t pa[] = {0x60, 0, 0, 0, 0, 0, 0, 0};
  writeBurst(0x7E, pa, sizeof(pa));
}

void setMHZ(float mhz)
{
  const uint32_t word = (uint32_t)((mhz * 65536.0f / 26.0f) + 0.5f);
  writeReg(FREQ2, (uint8_t)(word >> 16));
  writeReg(FREQ1, (uint8_t)(word >> 8));
  writeReg(FREQ0, (uint8_t)word);
}

bool echo_cc1101_version(void)
{
  const uint8_t part = readReg(PARTNUM);
  const uint8_t version = readReg(VERSION);
  return part == 0x00 && version != 0x00 && version != 0xFF;
}

bool cc1101_init(float freq)
{
#if defined(__AVR__)
  power_spi_enable();
#endif
  pinMode(SPI_MASTER_SS_PIN, OUTPUT);
  digitalWrite(SPI_MASTER_SS_PIN, HIGH);
  pinMode(CC_CS_PIN, OUTPUT);
  digitalWrite(CC_CS_PIN, HIGH);
  pinMode(CC_GDO0_PIN, INPUT);
  SPI.begin();
  strobe(SRES);
  delay(2);
  strobe(SFTX);
  strobe(SFRX);
  configureRadio(freq);
  return echo_cc1101_version();
}

float everblu_frequency_for_index(uint16_t index)
{
  return EVERBLU_FREQUENCY_FIRST + (float)index * EVERBLU_FREQUENCY_STEP;
}

static bool everblu_eeprom_ready(void)
{
#if defined(ESP8266) || defined(ESP32)
  static bool initialized = false;
  if (!initialized)
#if defined(ESP8266)
  {
    EEPROM.begin(EVERBLU_EEPROM_ADDRESS + 2);
    initialized = true;
  }
#else
    initialized = EEPROM.begin(EVERBLU_EEPROM_ADDRESS + 2);
#endif
  return initialized;
#else
  return true;
#endif
}

bool everblu_get_frequency_index(uint16_t &index)
{
  if (!everblu_eeprom_ready())
    return false;
  const uint16_t stored = (uint16_t)EEPROM.read(EVERBLU_EEPROM_ADDRESS) |
                          ((uint16_t)EEPROM.read(EVERBLU_EEPROM_ADDRESS + 1) << 8);
  if (stored == EVERBLU_EEPROM_INVALID || stored >= EVERBLU_FREQUENCY_COUNT)
    return false;
  index = stored;
  return true;
}

bool everblu_save_frequency_index(uint16_t index)
{
  if (index >= EVERBLU_FREQUENCY_COUNT || !everblu_eeprom_ready())
    return false;
  EEPROM.write(EVERBLU_EEPROM_ADDRESS, (uint8_t)index);
  EEPROM.write(EVERBLU_EEPROM_ADDRESS + 1, (uint8_t)(index >> 8));
#if defined(ESP8266) || defined(ESP32)
  return EEPROM.commit();
#else
  return true;
#endif
}

static bool enter_receive_mode(uint16_t timeoutMs)
{
  strobe(SIDLE);
  strobe(SRX);
  const uint32_t started = millis();
  while ((uint16_t)(millis() - started) < timeoutMs)
  {
    const uint8_t state = readReg(MARCSTATE) & 0x1F;
    if (state == 0x0D || state == 0x0E || state == 0x0F)
      return true;
    delay(1);
  }
  return false;
}

static void restore_receive_config(void)
{
  strobe(SIDLE);
  strobe(SFRX);
  writeReg(MDMCFG4, 0xF6);
  writeReg(MDMCFG3, 0x83);
  writeReg(PKTCTRL0, 0x00);
  writeReg(PKTLEN, 38);
  writeReg(SYNC1, 0x55);
  writeReg(SYNC0, 0x00);
}

static int receive_frame(uint8_t sizeBytes, uint16_t timeoutMs,
                         uint8_t *buffer, size_t bufferSize)
{
  const size_t wanted = ((size_t)sizeBytes * 11 / 8 + 1) * 4;
  if (wanted > bufferSize)
    return 0;

  writeReg(MCSM1, 0x0F);
  writeReg(MDMCFG2, 0x02);
  writeReg(SYNC1, 0x55);
  writeReg(SYNC0, 0x50);
  writeReg(MDMCFG4, 0xF6);
  writeReg(MDMCFG3, 0x83);
  writeReg(PKTCTRL0, 0x00);
  writeReg(PKTLEN, 1);
  strobe(SFRX);
  if (!enter_receive_mode(100))
  {
    restore_receive_config();
    return 0;
  }

  uint32_t started = millis();
  while (digitalRead(CC_GDO0_PIN) == LOW && (uint16_t)(millis() - started) < timeoutMs)
    delay(1);
  if (digitalRead(CC_GDO0_PIN) == LOW)
  {
    restore_receive_config();
    return 0;
  }

  uint8_t syncStatus = 0;
  while ((uint16_t)(millis() - started) < timeoutMs)
  {
    syncStatus = readReg(RXBYTES);
    if (syncStatus & 0x80)
    {
      restore_receive_config();
      return 0;
    }
    if (syncStatus & 0x7F)
      break;
    delay(2);
  }
  if (!(syncStatus & 0x7F))
  {
    restore_receive_config();
    return 0;
  }

  writeReg(SYNC1, 0xFF);
  writeReg(SYNC0, 0xF0);
  writeReg(MDMCFG4, 0xF8);
  writeReg(MDMCFG3, 0x83);
  writeReg(PKTCTRL0, 0x02);
  strobe(SFRX);
  if (!enter_receive_mode(100))
  {
    restore_receive_config();
    return 0;
  }

  started = millis();
  while (digitalRead(CC_GDO0_PIN) == LOW && (uint16_t)(millis() - started) < timeoutMs)
    delay(1);
  if (digitalRead(CC_GDO0_PIN) == LOW)
  {
    restore_receive_config();
    return 0;
  }

  uint16_t count = 0;
  bool overflow = false;
  while (count < wanted && (uint16_t)(millis() - started) < timeoutMs)
  {
    const uint8_t rxStatus = readReg(RXBYTES);
    if (rxStatus & 0x80)
    {
      overflow = true;
      break;
    }
    const uint8_t available = rxStatus & 0x7F;
    if (available)
    {
      uint8_t take = available;
      if ((size_t)count + take > bufferSize)
        take = (uint8_t)(bufferSize - count);
      readBurst(RXFIFO, buffer + count, take);
      count += take;
      if (!take)
        break;
    }
    delay(2);
  }
  restore_receive_config();
  return !overflow && count ? count : 0;
}

static bool send_meter_request(void)
{
  uint8_t wake[] = {0x55,0x55,0x55,0x55,0x55,0x55,0x55,0x55};
  uint8_t request[64];
  const int requestLength = make_radian_master_request(request, sizeof(request),
                                                        METER_YEAR, METER_SERIAL);
  if (!requestLength)
    return false;
  writeReg(MDMCFG2, 0x00);
  writeReg(PKTCTRL0, 0x02);
  strobe(SFTX);
  writeBurst(TXFIFO, wake, sizeof(wake));
  strobe(STX);
  uint8_t chunks = 76;
  uint32_t started = millis();
  while (chunks && (uint32_t)(millis() - started) < 3500)
  {
    const uint8_t txStatus = readReg(TXBYTES);
    if (txStatus & 0x80)
      break;
    if ((txStatus & 0x7F) <= 32)
    {
      writeBurst(TXFIFO, wake, sizeof(wake));
      --chunks;
    }
    delay(2);
  }
  if (chunks)
  {
    strobe(SIDLE);
    strobe(SFTX);
    return false;
  }

  started = millis();
  bool requestQueued = false;
  while ((uint32_t)(millis() - started) < 500)
  {
    const uint8_t txStatus = readReg(TXBYTES);
    if (txStatus & 0x80)
      break;
    if ((txStatus & 0x7F) <= 64 - requestLength)
    {
      if ((readReg(MARCSTATE) & 0x1F) != 0x13)
        break;
      writeBurst(TXFIFO, request, (uint8_t)requestLength);
      requestQueued = true;
      break;
    }
    delay(2);
  }
  if (!requestQueued)
  {
    strobe(SIDLE);
    strobe(SFTX);
    return false;
  }

  started = millis();
  bool requestSent = false;
  while ((uint32_t)(millis() - started) < 1000)
  {
    if ((readReg(MARCSTATE) & 0x1F) != 0x13)
    {
      requestSent = true;
      break;
    }
    delay(5);
  }
  strobe(SFTX);
  writeReg(MDMCFG2, 0x02);
  writeReg(PKTCTRL0, 0x00);
  return requestSent;
}

static bool read_meter_data(tmeter_data &data)
{
  memset(&data, 0, sizeof(data));
  data.valid = false;
  if (!send_meter_request())
    return false;

  uint8_t rx[684] = {0};
  uint8_t decoded[64] = {0};
  receive_frame(0x12, 150, rx, sizeof(rx));
  memset(rx, 0, sizeof(rx));
  const int rxLength = receive_frame(0x7C, 700, rx, sizeof(rx));
  if (!rxLength)
    return false;
  const uint8_t decodedSize = decode_4bitpbit_serial(rx, (size_t)rxLength,
                                                      decoded, sizeof(decoded));
  if (decodedSize < 49)
    return false;
  data.liters = (uint32_t)decoded[18] |
                ((uint32_t)decoded[19] << 8) |
                ((uint32_t)decoded[20] << 16) |
                ((uint32_t)decoded[21] << 24);
  data.battery_left = decoded[31];
  data.time_start = decoded[44];
  data.time_end = decoded[45];
  data.reads_counter = decoded[48];
  data.valid = data.liters != 0 || data.reads_counter != 0;
  return data.valid;
}

bool get_meter_data_at(float mhz, tmeter_data &data)
{
  if (!cc1101_init(mhz))
  {
    memset(&data, 0, sizeof(data));
    data.valid = false;
    return false;
  }
  return read_meter_data(data);
}

bool get_meter_data(tmeter_data &data)
{
  uint16_t index;
  memset(&data, 0, sizeof(data));
  data.valid = false;
  if (!everblu_get_frequency_index(index))
    return false;
  return get_meter_data_at(everblu_frequency_for_index(index), data);
}
