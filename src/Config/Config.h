/*!
 * \addtogroup	Config
 * \brief		Brief description of this module
 * \details		Centralised compile-time configuration: pin map, network
 *				parameters and behavioural constants for the attendance device.
 * \author		Salehi.K
 * \date		2026-06-15
 * \version		1.0
 * \note		Any changes must be written here:
 * <version>	<date>		<description>
 * 1.0			2026-06-15	Initial extraction into dedicated module
 */
#pragma once

/* .......................... includes and defines .......................... */
/* #include <system file> - compiler specific headers include */
#include <Arduino.h>

/* #include <project def> - chip specific drivers include */

/* #include "h of modulus" - project specific includes */

/* #define - Define global modules global types */

/* ---- Network ----
 * NOTE: fill these in with your own values before flashing.
 * Watch out for hidden characters in phone-hotspot SSIDs (e.g. a trailing
 * space) - the ESP8266 joins by exact SSID bytes. The boot-time Wi-Fi scan
 * in Network.cpp prints the exact SSID bytes to help you spot mismatches.
 */
#define WIFI_SSID         "YOUR_WIFI_SSID"
#define WIFI_PASSWORD     "YOUR_WIFI_PASSWORD"
#define SERVER_HOST       "192.168.1.50"      /* your PC's IP on the network   */
#define SERVER_PORT       5000
#define SERVER_PATH       "/punch"
#define DEVICE_ID         "TERMINAL-01"     /* identifies this terminal      */
#define WIFI_RETRY_MS     500               /* delay between connect tries   */
#define WIFI_MAX_RETRY    20                /* boot-time connect attempts    */

/* ---- I2C OLED (SSD1306, 128x64) ----
 * NodeMCU default I2C: SDA = D2 (GPIO4), SCL = D1 (GPIO5)
 */
#define OLED_SDA_PIN      4    /* D2 */
#define OLED_SCL_PIN      5    /* D1 */
#define OLED_WIDTH        128
#define OLED_HEIGHT       64
#define OLED_I2C_ADDR     0x3C /* common for 0.96" modules (some are 0x3D) */
#define OLED_RESET_PIN    -1   /* share ESP reset */

/* ---- AS608 Fingerprint over SoftwareSerial ----
 * Sensor TX -> ESP RX pin ; Sensor RX -> ESP TX pin.
 */
#define FP_RX_PIN         13   /* D7 (GPIO13) - ESP receives from sensor TX */
#define FP_TX_PIN         15   /* D8 (GPIO15) - ESP transmits to sensor RX  */
#define FP_BAUD           57600

/* ---- 1x4 Keypad (4 momentary buttons) ---- */
#define KEY_OK_PIN        14     /* D5 (GPIO14) - active LOW, internal pullup [key number 1]   */
#define KEY_BACK_PIN      2     /* D4 (GPIO2) - active LOW, internal pullup [key number 2]     */
#define KEY_UP_PIN        10   /* SDD3 (GPIO10)  - active LOW, internal pullup [key number 3]  */
#define KEY_DOWN_PIN      0   /* D3 (GPIO0) - active LOW, internal pullup [key number 4]     */
#define KEY_DEBOUNCE_MS   40

/* ---- Active Buzzer (drive HIGH = sound) ---- */
#define BUZZER_PIN        12   /* D6 (GPIO12) */

/* ---- Behaviour ---- */
#define ADMIN_ENROLL_MAX_ID  127  /* AS608 page range typically 0..127 */

/* .......................... types and variables .......................... */
/* namespace - namespace declarations */

/* class - class declarations */

/* typedef - variable declarations (extern) global function prototypes */

/* global var - (extern) */


/* ............................. declarations .............................. */
/* global function prototypes */
