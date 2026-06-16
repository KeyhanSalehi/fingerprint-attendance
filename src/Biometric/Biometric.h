/*!
 * \addtogroup	Biometric
 * \brief		AS608 optical fingerprint sensor interface
 * \details		Wraps Adafruit_Fingerprint over SoftwareSerial. Provides a
 *				single-shot match call for the UI loop and a guided two-scan
 *				enrolment routine that stores templates to sensor flash.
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
namespace Biometric {

/* class - class declarations */

/* typedef - variable declarations (extern) global function prototypes */

/*! \brief Result codes returned by matchOnce(). */
enum MatchResult : int8_t {
	MATCH       =  1,   /*!< recognised; outId valid          */
	NO_FINGER   =  0,   /*!< no finger on the sensor          */
	READ_ERROR  = -1,   /*!< imaging / communication failure  */
	NOT_FOUND   = -2,   /*!< finger present but not enrolled  */
};

/*! \brief Progress callback type used during enrolment. */
typedef void (*StatusCb)(const String &msg);

/* global var - (extern) */


/* ............................. declarations .............................. */
/* global function prototypes */

/*!
 * \brief	Open the SoftwareSerial link and verify the sensor password.
 * \return	true if the AS608 responded.
 */
bool begin(void);

/*! \brief Whether the sensor initialised successfully. */
bool isReady(void);

/*! \brief Number of templates currently stored on the sensor. */
uint16_t templateCount(void);

/*!
 * \brief	Single non-accumulating match attempt.
 * \param	outId  receives the matched template id on MATCH.
 * \return	a MatchResult code.
 */
int matchOnce(uint16_t &outId);

/*!
 * \brief	Guided two-scan enrolment, stored at the given id.
 * \param	id      destination template slot.
 * \param	status  progress callback (may be nullptr).
 * \return	true on success.
 */
bool enroll(uint16_t id, StatusCb status);

/*!
 * \brief	Find the lowest free template id.
 * \return	id in [1..ADMIN_ENROLL_MAX_ID], or -1 if memory is full.
 */
int nextFreeId(void);

} /* namespace Biometric */
