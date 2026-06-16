/*!
 * \addtogroup	Feedback
 * \brief		Implementation of the Feedback module
 * \details		Drives an active buzzer with short blocking tones. Durations
 *				are intentionally small so the non-blocking UI is not stalled.
 * \author		Salehi.K
 * \date		2026-06-15
 * \version		1.0
 * \note		Any changes must be written here:
 * <version>	<date>		<description>
 * 1.0			2026-06-15	Initial implementation
 */

/* .......................... includes and defines .......................... */
/* #include <system file> - compiler specific headers include */

/* #include <project def> - chip specific drivers include */

/* #include "h of modulus" - project specific includes */
#include "Feedback.h"
#include "../Config/Config.h"

/* #define - Define local to single module */


/* .......................... types and variables .......................... */
/* class - Types local to the single module */

/* typedef - Types local to the single module */

/* global var - Global variable declarations */

/* static local var - Declaration of local variables to the module */


/* ....................... functions and declarations ....................... */
/* local function prototypes - prototype functions local to the module */
static void beep(uint16_t on_ms, uint16_t off_ms);

/* namespace - namespace declarations */
namespace Feedback {

/* class functions - Implementation of global functions of the module */

/* global functions - Implementation of global functions of the module */
void begin(void) {
	pinMode(BUZZER_PIN, OUTPUT);
	digitalWrite(BUZZER_PIN, HIGH);
	success();	
}

void key(void) {
	beep(20, 0);
}

void success(void) {
	beep(80, 60);
	beep(120, 0);
}

void error(void) {
	beep(250, 80);
	beep(250, 0);
}

} /* namespace Feedback */

/* local functions - Implementation of local functions of the module */
static void beep(uint16_t on_ms, uint16_t off_ms) {
	digitalWrite(BUZZER_PIN, HIGH);
	delay(on_ms);
	digitalWrite(BUZZER_PIN, LOW);
	if (off_ms) {
		delay(off_ms);
	}
}

/* ISR functions - Implementation of local functions of the module */
