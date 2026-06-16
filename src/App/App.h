/*!
 * \addtogroup	App
 * \brief		Non-blocking UI state machine
 * \details		Orchestrates the keypad, OLED, fingerprint sensor, buzzer and
 *				network modules. Implements the Idle -> Menu -> Clock / Enroll
 *				-> Result flow. Clock In/Out is chosen from the menu before the
 *				scan.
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
namespace App {

/* class - class declarations */

/* typedef - variable declarations (extern) global function prototypes */

/* global var - (extern) */


/* ............................. declarations .............................. */
/* global function prototypes */

/*! \brief Reset the state machine to Idle. Call once after subsystems init. */
void begin(void);

/*! \brief Advance the state machine one step. Call every loop(). */
void tick(void);

} /* namespace App */
