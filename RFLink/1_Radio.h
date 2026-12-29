// ************************************* //
// * Arduino Project RFLink-esp        * //
// * https://github.com/couin3/RFLink  * //
// * 2018..2020 Stormteam - Marc RIVES * //
// * More details in RFLink.ino file   * //
// ************************************* //

#ifndef Radio_h
#define Radio_h

#include <Arduino.h>

#define TRANSMITTER_STABLE_DELAY_US 500 // 500        // Delay to let the transmitter become stable (Note: Aurel RTX MID needs 500µS/0,5ms).
#define PULLUP_RF_RX_DATA_0 false       // false      // Sometimes a pullup in needed on RX data pin
// #define RFM69_ENABLED                   // use RF69OOK_IRQ_PIN as RX/TX_DATA

#ifdef RFM69_ENABLED
#undef BUILTIN_LED
#define BUILTIN_LED 9
#endif

// PIN Definition
//
extern uint8_t PIN_RF_RX_PMOS;
extern uint8_t PIN_RF_RX_NMOS;
extern uint8_t PIN_RF_RX_VCC;
extern uint8_t PIN_RF_RX_GND;
extern uint8_t PIN_RF_RX_NA;
extern uint8_t PIN_RF_RX_DATA;
extern uint8_t PIN_RF_TX_PMOS;
extern uint8_t PIN_RF_TX_NMOS;
extern uint8_t PIN_RF_TX_VCC;
extern uint8_t PIN_RF_TX_GND;
extern uint8_t PIN_RF_TX_NA;
extern uint8_t PIN_RF_TX_DATA;
extern boolean PULLUP_RF_RX_DATA;

#ifdef ESP8266
// ESP8266 D1 Mini
#define PIN_RF_RX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_RX_NMOS_0 NOT_A_PIN // RXB6 is powered directly; D5 is SPI SCK
#define PIN_RF_RX_VCC_0 NOT_A_PIN  // Power to the receiver on this pin
#define PIN_RF_RX_GND_0 NOT_A_PIN  // Ground to the receiver on this pin
#define PIN_RF_RX_NA_0 NOT_A_PIN   // Alt. RX_DATA. Forced as input
#define PIN_RF_RX_DATA_0 16        // D0/GPIO16; RXB6 data input
#define PIN_RF_TX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_TX_NMOS_0 NOT_A_PIN // FS1000A is powered directly; D7 is SPI MOSI
#define PIN_RF_TX_VCC_0 NOT_A_PIN  // +5 volt / Vcc power to the transmitter on this pin
#define PIN_RF_TX_GND_0 NOT_A_PIN  // Ground power to the transmitter on this pin
#define PIN_RF_TX_NA_0 NOT_A_PIN   // Spare RX pin. Forced as input
#define PIN_RF_TX_DATA_0 4         // D2/GPIO4; data to the 433Mhz transmitter
#endif

#ifdef ESP32
#define PIN_RF_RX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_RX_NMOS_0 NOT_A_PIN // Low Side N-MOSFET, active on HIGH level
#define PIN_RF_RX_VCC_0 27         // Power to the receiver on this pin
#define PIN_RF_RX_GND_0 13         // Ground to the receiver on this pin
#define PIN_RF_RX_NA_0 14          // Alt. RX_DATA. Forced as input
#define PIN_RF_RX_DATA_0 12        // On this input, the 433Mhz-RF signal is received. LOW when no signal.
#define PIN_RF_TX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_TX_NMOS_0 NOT_A_PIN // Low Side N-MOSFET, active on HIGH level
#define PIN_RF_TX_VCC_0 4          // +5 volt / Vcc power to the transmitter on this pin
#define PIN_RF_TX_GND_0 16         // Ground power to the transmitter on this pin
#define PIN_RF_TX_NA_0 17          // Spare RX pin. Forced as input
#define PIN_RF_TX_DATA_0 2         // Data to the 433Mhz transmitter on this pin
#endif

#ifdef __AVR_ATmega328P__
#define PIN_RF_RX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_RX_NMOS_0 NOT_A_PIN // Low Side N-MOSFET, active on HIGH level
#define PIN_RF_RX_VCC_0 4          // Power to the receiver on this pin
#define PIN_RF_RX_GND_0 NOT_A_PIN  // Ground to the receiver on this pin
#define PIN_RF_RX_NA_0 NOT_A_PIN   // Alt. RX_DATA. Forced as input
#define PIN_RF_RX_DATA_0 2         // On this input, the 433Mhz-RF signal is received. LOW when no signal.
#define PIN_RF_TX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_TX_NMOS_0 NOT_A_PIN // Low Side N-MOSFET, active on HIGH level
#define PIN_RF_TX_VCC_0 7          // +5 volt / Vcc power to the transmitter on this pin
#define PIN_RF_TX_GND_0 NOT_A_PIN  // Ground power to the transmitter on this pin
#define PIN_RF_TX_NA_0 NOT_A_PIN   // Spare RX pin. Forced as input
#define PIN_RF_TX_DATA_0 8         // Data to the 433Mhz transmitter on this pin
#endif

#ifdef __AVR_ATmega328P__
// CC1101 pin 1 -> GND and pin 2 -> 3.3 V (power connections, not GPIO).
#define PIN_CC1101_GDO0 3       // CC1101 pin 3
#define PIN_CC1101_CSN 9        // CC1101 pin 4
#define PIN_CC1101_SPI_SCK 13   // CC1101 pin 5
#define PIN_CC1101_SPI_MOSI 11  // CC1101 pin 6
#define PIN_CC1101_SPI_MISO 12  // CC1101 pin 7
#define PIN_CC1101_SPI_SS 10    // MCU hardware SS; not connected to CC1101
#endif

#ifdef ESP8266
// Wemos/LOLIN D1 mini: HSPI uses D5/D6/D7. GPIO15/D8 must be low at reset.
#define PIN_CC1101_GDO0 5       // D1/GPIO5, CC1101 pin 3
#define PIN_CC1101_CSN 15       // D8/GPIO15, CC1101 pin 4
#define PIN_CC1101_SPI_SCK 14   // D5/GPIO14, CC1101 pin 5
#define PIN_CC1101_SPI_MOSI 13  // D7/GPIO13, CC1101 pin 6
#define PIN_CC1101_SPI_MISO 12  // D6/GPIO12, CC1101 pin 7
#define PIN_CC1101_SPI_SS 15    // Manual CSN; ESP8266 HSPI has no separate SS
#endif

#ifdef ESP32
// DOIT ESP32 DevKit V1 default VSPI pins.
#define PIN_CC1101_GDO0 26
#define PIN_CC1101_CSN 25
#define PIN_CC1101_SPI_SCK 18
#define PIN_CC1101_SPI_MOSI 23
#define PIN_CC1101_SPI_MISO 19
#define PIN_CC1101_SPI_SS 25
#endif

#ifdef __AVR_ATmega2560__
#define PIN_RF_RX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_RX_NMOS_0 NOT_A_PIN // Low Side N-MOSFET, active on HIGH level
#define PIN_RF_RX_VCC_0 16         // Power to the receiver on this pin
#define PIN_RF_RX_GND_0 NOT_A_PIN  // Ground to the receiver on this pin
#define PIN_RF_RX_NA_0 NOT_A_PIN   // Alt. RX_DATA. Forced as input
#define PIN_RF_RX_DATA_0 19        // On this input, the 433Mhz-RF signal is received. LOW when no signal.
#define PIN_RF_TX_PMOS_0 NOT_A_PIN // High Side P-MOSFET, active on LOW level
#define PIN_RF_TX_NMOS_0 NOT_A_PIN // Low Side N-MOSFET, active on HIGH level
#define PIN_RF_TX_VCC_0 15         // +5 volt / Vcc power to the transmitter on this pin
#define PIN_RF_TX_GND_0 NOT_A_PIN  // Ground power to the transmitter on this pin
#define PIN_RF_TX_NA_0 NOT_A_PIN   // Spare RX pin. Forced as input
#define PIN_RF_TX_DATA_0 14        // Data to the 433Mhz transmitter on this pin
#endif

#ifdef __AVR_ATmega2560__
// CC1101 pin 1 -> GND and pin 2 -> 3.3 V (power connections, not GPIO).
#define PIN_CC1101_GDO0 3       // CC1101 pin 3
#define PIN_CC1101_CSN 9        // CC1101 pin 4
#define PIN_CC1101_SPI_SCK 52   // CC1101 pin 5
#define PIN_CC1101_SPI_MOSI 51  // CC1101 pin 6
#define PIN_CC1101_SPI_MISO 50  // CC1101 pin 7
#define PIN_CC1101_SPI_SS 53    // MCU hardware SS; not connected to CC1101
#endif

#if !defined(__AVR_ATmega328P__) && !defined(__AVR_ATmega2560__) && \
    !defined(ESP8266) && !defined(ESP32)
#define PIN_CC1101_GDO0 3
#define PIN_CC1101_CSN 9
#define PIN_CC1101_SPI_SCK SCK
#define PIN_CC1101_SPI_MOSI MOSI
#define PIN_CC1101_SPI_MISO MISO
#define PIN_CC1101_SPI_SS 10
#endif

enum Radio_State
{
    Radio_OFF,
    Radio_RX,
    Radio_TX,
    Radio_NA
};

void set_Radio_mode(Radio_State new_state);
#if (defined(ESP8266) || defined(ESP32))
void show_Radio_Pin();
#endif // ESP8266 || ESP32
#endif // Radio_h