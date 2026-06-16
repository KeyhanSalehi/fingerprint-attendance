/*!
 * \addtogroup	Keypad
 * \brief		1x4 momentary keypad with software debounce
 * \details		Scans four buttons (Up / Down / OK / Back), debounces each
 *				independently and reports a single event on the press edge.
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
namespace Keypad {

/* class - class declarations */

/* typedef - variable declarations (extern) global function prototypes */

/*! \brief Logical key events produced by the keypad. */
enum Key : uint8_t { NONE = 0, OK, BACK, UP, DOWN };

/* global var - (extern) */


/* ............................. declarations .............................. */
/* global function prototypes */

/*! \brief Configure keypad GPIOs. Call once from setup(). */
void begin(void);

/*!
 * \brief	Non-blocking scan. Call every loop().
 * \return	Exactly one Key on a fresh press edge, otherwise NONE.
 */
Key poll(void);

} /* namespace Keypad */
