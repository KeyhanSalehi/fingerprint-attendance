/*!
 * \addtogroup	Network
 * \brief		WiFi link management and HTTP JSON data pump
 * \details		Connects the station to the configured AP, supervises
 *				reconnection and POSTs attendance punches as JSON to the PC
 *				backend defined in Config.h.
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
namespace Network {

/* class - class declarations */

/* typedef - variable declarations (extern) global function prototypes */

/* global var - (extern) */


/* ............................. declarations .............................. */
/* global function prototypes */

/*! \brief Start the station and attempt the initial connection. */
void begin(void);

/*! \brief true when associated and an IP is assigned. */
bool isUp(void);

/*! \brief Current local IP as a string (empty when down). */
String ip(void);

/*! \brief Non-blocking reconnect supervisor. Call from loop(). */
void supervise(void);

/*!
 * \brief	POST an attendance punch as JSON.
 * \param	fingerprintId  matched template id.
 * \param	action         "clock_in" or "clock_out".
 * \return	true on HTTP 2xx, false on link-down / HTTP error.
 */
bool sendPunch(uint16_t fingerprintId, const char *action);

} /* namespace Network */
