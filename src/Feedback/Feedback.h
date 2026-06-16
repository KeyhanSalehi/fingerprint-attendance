/*!
 * \addtogroup	Feedback
 * \brief		Active buzzer audible feedback
 * \details		Provides simple blocking tones for key presses, successful
 *				fingerprint matches and error conditions.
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
namespace Feedback {

/* class - class declarations */

/* typedef - variable declarations (extern) global function prototypes */

/* global var - (extern) */


/* ............................. declarations .............................. */
/* global function prototypes */

/*! \brief Configure the buzzer GPIO. Call once from setup(). */
void begin(void);

/*! \brief Short tick used on each key press. */
void key(void);

/*! \brief Rising two-tone chime on a recognised fingerprint. */
void success(void);

/*! \brief Long double buzz on error / unrecognised scan. */
void error(void);

} /* namespace Feedback */
