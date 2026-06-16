/*!
 * \addtogroup	Keypad
 * \brief		Implementation of the Keypad module
 * \details		Per-key debounce state machine. Pull-up buttons are active LOW;
 *				the ESP8266 strapping pins GPIO15 (active HIGH, external
 *				pulldown) and GPIO16 (external pull-up required) are handled by
 *				the per-button 'usePullup' flag.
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
#include "Keypad.h"
#include "../Config/Config.h"

/* #define - Define local to single module */


/* .......................... types and variables .......................... */
/* class - Types local to the single module */

/* typedef - Types local to the single module */
typedef struct {
	uint8_t  pin;
	bool     usePullup;   
	bool     lastStable;  /* debounced level (true = pressed)    */
	bool     lastRead;
	uint32_t lastChange;
} Button;

/* global var - Global variable declarations */

/* static local var - Declaration of local variables to the module */
static Button s_btns[4] = {
	{ KEY_OK_PIN,   true,  false, false, 0 },
	{ KEY_BACK_PIN, true,  false, false, 0 },
	{ KEY_UP_PIN,   true,  false, false, 0 },
	{ KEY_DOWN_PIN, true,  false, false, 0 },
};


/* ....................... functions and declarations ....................... */
/* local function prototypes - prototype functions local to the module */

/* namespace - namespace declarations */
namespace Keypad {

/* class functions - Implementation of global functions of the module */

/* global functions - Implementation of global functions of the module */
void begin(void) {
	pinMode(KEY_OK_PIN,   INPUT_PULLUP);
	pinMode(KEY_BACK_PIN, INPUT_PULLUP);
	pinMode(KEY_UP_PIN,   INPUT_PULLUP);
	pinMode(KEY_DOWN_PIN, INPUT_PULLUP);
}

Key poll(void) {
	Key event = NONE;
	uint32_t now = millis();

	for (uint8_t i = 0; i < 4; i++) {
		Button &b = s_btns[i];
		int raw = digitalRead(b.pin);
		bool pressed = b.usePullup ? (raw == LOW) : (raw == HIGH);

		if (pressed != b.lastRead) {
			b.lastRead = pressed;
			b.lastChange = now;
		}
		if ((now - b.lastChange) >= KEY_DEBOUNCE_MS && pressed != b.lastStable) {
			b.lastStable = pressed;
			if (pressed) {                       /* fire on press edge only */
				event = static_cast<Key>(1 + i);
			}
		}
	}
	return event;
}

} /* namespace Keypad */

/* local functions - Implementation of local functions of the module */

/* ISR functions - Implementation of local functions of the module */
