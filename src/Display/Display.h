/*!
 * \addtogroup	Display
 * \brief		SSD1306 OLED rendering helpers
 * \details		Thin wrapper over Adafruit_SSD1306 providing an idle status
 *				screen and a generic title/body screen used by the UI state
 *				machine. Fails gracefully when the panel is absent.
 * \author		Salehi.K
 * \date		2026-06-15
 * \version		1.0
 * \note		Any changes must be written here:
 * <version>	<date>		<description>
 * 1.0			2026-06-15	Initial implementation
 */
#pragma once

/* .......................... includes and defines .......................... */
/* #include <system file> - compiler specific headers include */
#include <Arduino.h>

/* #include <project def> - chip specific drivers include */

/* #include "h of modulus" - project specific includes */

/* #define - Define global modules global types */


/* .......................... types and variables .......................... */
/* namespace - namespace declarations */
namespace Display {

/* class - class declarations */

/* typedef - variable declarations (extern) global function prototypes */

/* global var - (extern) */


/* ............................. declarations .............................. */
/* global function prototypes */

/*!
 * \brief	Initialise I2C and the SSD1306 panel.
 * \return	true if the panel responded, false otherwise.
 */
bool begin(void);

/*! \brief Whether the panel initialised successfully. */
bool isReady(void);

/*! \brief Generic screen: title line plus up to three body lines. */
void screen(const String &title, const String &l1 = "",
            const String &l2 = "", const String &l3 = "");

/*! \brief Idle/standby screen showing WiFi status and IP. */
void idle(bool wifiUp, const String &ip);

} /* namespace Display */
