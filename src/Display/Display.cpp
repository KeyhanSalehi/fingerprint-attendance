/*!
 * \addtogroup	Display
 * \brief		Implementation of the Display module
 * \details		Owns the Adafruit_SSD1306 instance and exposes a small set of
 *				screen helpers. All draw calls are no-ops when the panel did not
 *				initialise so the rest of the firmware can run headless.
 * \author		Salehi.K
 * \date		2026-06-15
 * \version		1.0
 * \note		Any changes must be written here:
 * <version>	<date>		<description>
 * 1.0			2026-06-15	Initial implementation
 */

/* .......................... includes and defines .......................... */
/* #include <system file> - compiler specific headers include */
#include <Wire.h>

/* #include <project def> - chip specific drivers include */
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

/* #include "h of modulus" - project specific includes */
#include "Display.h"
#include "../Config/Config.h"

/* #define - Define local to single module */


/* .......................... types and variables .......................... */
/* class - Types local to the single module */

/* typedef - Types local to the single module */

/* global var - Global variable declarations */

/* static local var - Declaration of local variables to the module */
static Adafruit_SSD1306 s_oled(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN);
static bool s_ready = false;


/* ....................... functions and declarations ....................... */
/* local function prototypes - prototype functions local to the module */

/* namespace - namespace declarations */
namespace Display {

/* class functions - Implementation of global functions of the module */

/* global functions - Implementation of global functions of the module */
bool begin(void) {
	Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
	s_ready = s_oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR);
	if (s_ready) {
		s_oled.clearDisplay();
		s_oled.setTextColor(SSD1306_WHITE);
		s_oled.display();
	}
	return s_ready;
}

bool isReady(void) {
	return s_ready;
}

void screen(const String &title, const String &l1,
            const String &l2, const String &l3) {
	if (!s_ready) {
		return;
	}
	s_oled.clearDisplay();
	s_oled.setTextSize(1);
	s_oled.setCursor(0, 0);
	s_oled.println(title);
	s_oled.drawLine(0, 10, OLED_WIDTH - 1, 10, SSD1306_WHITE);
	s_oled.setCursor(0, 16);
	if (l1.length()) s_oled.println(l1);
	if (l2.length()) s_oled.println(l2);
	if (l3.length()) s_oled.println(l3);
	s_oled.display();
}

void idle(bool wifiUp, const String &ip) {
	if (!s_ready) {
		return;
	}
	s_oled.clearDisplay();
	s_oled.setTextSize(2);
	s_oled.setCursor(0, 4);
	s_oled.println("ATTEND.");
	s_oled.setTextSize(1);
	s_oled.setCursor(0, 28);
	s_oled.println(wifiUp ? "WiFi: ONLINE" : "WiFi: OFFLINE");
	s_oled.setCursor(0, 40);
	s_oled.println(wifiUp ? ip : String("reconnecting..."));
	s_oled.setCursor(0, 54);
	s_oled.println("[OK] Menu");
	s_oled.display();
}

} /* namespace Display */

/* local functions - Implementation of local functions of the module */

/* ISR functions - Implementation of local functions of the module */
