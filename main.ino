/*!
 * \addtogroup	main
 * \brief		Implementation of the main module
 * \details		Top-level orchestrator for the Time & Attendance terminal.
 *				Initialises every subsystem module in setup() and drives the
 *				non-blocking UI state machine from loop(). All real logic lives
 *				in the per-module folders under src/.
 *
 *				Module map (src/<Module>/<Module>.{h,cpp}):
 *				  Config    - pin map + network parameters
 *				  Feedback  - active buzzer tones
 *				  Keypad    - 1x4 keypad with software debounce
 *				  Display   - SSD1306 OLED helpers
 *				  Biometric - AS608 fingerprint match / enroll
 *				  Network   - WiFi link + HTTP JSON data pump
 *				  App       - UI state machine
 *
 * \author		Salehi.K
 * \date		2026-06-15
 * \version		1.0
 * \note		Target: ESP8266 (NodeMCU) Arduino core.
 * <version>	<date>		<description>
 * 1.0			2026-06-15	Split monolithic sketch into modules
 */

/* .......................... includes and defines .......................... */
/* #include <system file> - compiler specific headers include */
#include <Arduino.h>

/* #include <project def> - chip specific drivers include */

/* #include "h of modulus" - project specific includes */
#include "src/Config/Config.h"
#include "src/Feedback/Feedback.h"
#include "src/Keypad/Keypad.h"
#include "src/Display/Display.h"
#include "src/Biometric/Biometric.h"
#include "src/Network/Network.h"
#include "src/App/App.h"

/* #define - Define local to single module */

/* .......................... types and variables .......................... */
/* class - Types local to the single module */

/* typedef - Types local to the single module */

/* global var - Global variable declarations */

/* static local var - Declaration of local variables to the module */

/* ....................... functions and declarations ....................... */
/* local function prototypes - prototype functions local to the module */

/* namespace - namespace declarations */

/* class functions - Implementation of global functions of the module */

/* global functions - Implementation of global functions of the module */
void setup(void) {
	Serial.begin(115200);
	delay(200);
	Serial.println(F("\n[Attendance] boot"));

	Feedback::begin();
	Keypad::begin();

	if (!Display::begin()) {
		Serial.println(F("[OLED] init failed (check addr/wiring)"));
		Feedback::error();   /* keep running headless, but warn */
	} else {
		Display::screen("BOOT", "Starting...");
	}

	if (!Biometric::begin()) {
		Serial.println(F("[AS608] not found"));
		Display::screen("BOOT", "Fingerprint:", "NOT FOUND", "check wiring");
		Feedback::error();
		delay(1500);
	} else {
		Serial.printf("[AS608] ok, %u templates\n", Biometric::templateCount());
	}

  Display::screen("BOOT", "WiFi connect...");
	Network::begin();
	Serial.println(Network::isUp() ? "[WiFi] connected" : "[WiFi] offline");

	App::begin();
	Feedback::success();
}

void loop(void) {
	App::tick();
	delay(5);   /* small yield; keeps WiFi stack & SoftwareSerial happy */
	yield();
}

/* local functions - Implementation of local functions of the module */

/* ISR functions - Implementation of local functions of the module */
