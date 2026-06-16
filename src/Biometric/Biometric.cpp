/*!
 * \addtogroup	Biometric
 * \brief		Implementation of the Biometric module
 * \details		Owns the SoftwareSerial port and the Adafruit_Fingerprint
 *				driver instance. matchOnce() is intended to be polled from the
 *				UI loop; enroll() blocks while guiding the user through two
 *				captures.
 * \author		Salehi.K
 * \date		2026-06-15
 * \version		1.0
 * \note		Any changes must be written here:
 * <version>	<date>		<description>
 * 1.0			2026-06-15	Initial implementation
 */

/* .......................... includes and defines .......................... */
/* #include <system file> - compiler specific headers include */
#include <SoftwareSerial.h>

/* #include <project def> - chip specific drivers include */
#include <Adafruit_Fingerprint.h>

/* #include "h of modulus" - project specific includes */
#include "Biometric.h"
#include "../Config/Config.h"

/* #define - Define local to single module */


/* .......................... types and variables .......................... */
/* class - Types local to the single module */

/* typedef - Types local to the single module */

/* global var - Global variable declarations */

/* static local var - Declaration of local variables to the module */
static SoftwareSerial        s_fpSerial(FP_RX_PIN, FP_TX_PIN);
static Adafruit_Fingerprint  s_finger(&s_fpSerial);
static bool                  s_ready = false;


/* ....................... functions and declarations ....................... */
/* local function prototypes - prototype functions local to the module */
static void report(Biometric::StatusCb cb, const String &msg);

/* namespace - namespace declarations */
namespace Biometric {

/* class functions - Implementation of global functions of the module */

/* global functions - Implementation of global functions of the module */
bool begin(void) {
	s_fpSerial.begin(FP_BAUD);
	delay(100);
	s_ready = s_finger.verifyPassword();
	return s_ready;
}

bool isReady(void) {
	return s_ready;
}

uint16_t templateCount(void) {
	if (!s_ready) {
		return 0;
	}
	s_finger.getTemplateCount();
	return s_finger.templateCount;
}

int matchOnce(uint16_t &outId) {
	if (!s_ready) {
		return READ_ERROR;
	}

	uint8_t p = s_finger.getImage();
	if (p == FINGERPRINT_NOFINGER) {
		return NO_FINGER;
	}
	if (p != FINGERPRINT_OK) {
		return READ_ERROR;
	}

	if (s_finger.image2Tz() != FINGERPRINT_OK) {
		return READ_ERROR;
	}

	p = s_finger.fingerSearch();
	if (p == FINGERPRINT_OK) {
		outId = s_finger.fingerID;
		return MATCH;
	}
	if (p == FINGERPRINT_NOTFOUND) {
		return NOT_FOUND;
	}
	return READ_ERROR;
}

bool enroll(uint16_t id, StatusCb status) {
	if (!s_ready) {
		return false;
	}
	int p = -1;

	report(status, "Place finger...");
	while (p != FINGERPRINT_OK) {
		p = s_finger.getImage();
		if (p == FINGERPRINT_NOFINGER) { delay(50); continue; }
		if (p != FINGERPRINT_OK) { report(status, "Image error"); return false; }
	}
	if (s_finger.image2Tz(1) != FINGERPRINT_OK) {
		report(status, "Convert err 1");
		return false;
	}

	report(status, "Remove finger");
	delay(1500);
	while (s_finger.getImage() != FINGERPRINT_NOFINGER) {
		delay(50);
	}

	report(status, "Place again...");
	p = -1;
	while (p != FINGERPRINT_OK) {
		p = s_finger.getImage();
		if (p == FINGERPRINT_NOFINGER) { delay(50); continue; }
		if (p != FINGERPRINT_OK) { report(status, "Image error"); return false; }
	}
	if (s_finger.image2Tz(2) != FINGERPRINT_OK) {
		report(status, "Convert err 2");
		return false;
	}

	if (s_finger.createModel() != FINGERPRINT_OK) {
		report(status, "No match");
		return false;
	}
	if (s_finger.storeModel(id) != FINGERPRINT_OK) {
		report(status, "Store fail");
		return false;
	}

	report(status, "Saved ID " + String(id));
	return true;
}

int nextFreeId(void) {
	if (!s_ready) {
		return -1;
	}
	for (uint16_t id = 1; id <= ADMIN_ENROLL_MAX_ID; id++) {
		/* loadModel fails on an empty slot => first free id */
		if (s_finger.loadModel(id) != FINGERPRINT_OK) {
			return id;
		}
	}
	return -1;
}

} /* namespace Biometric */

/* local functions - Implementation of local functions of the module */
static void report(Biometric::StatusCb cb, const String &msg) {
	if (cb) {
		cb(msg);
	}
}

/* ISR functions - Implementation of local functions of the module */
