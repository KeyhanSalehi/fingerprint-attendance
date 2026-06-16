/*!
 * \addtogroup	App
 * \brief		Implementation of the App module
 * \details		Owns all UI state. Each state has a dedicated handler invoked
 *				from tick(). Only the enrolment capture is intentionally
 *				blocking; every other path returns promptly so WiFi and serial
 *				stacks keep running.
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
#include "App.h"
#include "../Config/Config.h"
#include "../Feedback/Feedback.h"
#include "../Keypad/Keypad.h"
#include "../Display/Display.h"
#include "../Biometric/Biometric.h"
#include "../Network/Network.h"

/* #define - Define local to single module */
#define IDLE_REFRESH_MS  1000

/* .......................... types and variables .......................... */
/* class - Types local to the single module */

/* typedef - Types local to the single module */
enum class State : uint8_t {
	IDLE,    /*!< standby, shows connection status */
	MENU,    /*!< choose action                    */
	CLOCK,   /*!< waiting for finger; mode set     */
	ENROLL,  /*!< admin enrolment                  */
	RESULT,  /*!< transient feedback screen        */
};

enum class MenuItem : uint8_t { CLOCK_IN = 0, CLOCK_OUT, ENROLL, COUNT };

/* global var - Global variable declarations */

/* static local var - Declaration of local variables to the module */
static State       s_state       = State::IDLE;
static MenuItem    s_menuSel      = MenuItem::CLOCK_IN;
static const char *s_clockAction  = "clock_in";
static uint32_t    s_resultUntil   = 0;
static uint32_t    s_idleRefresh   = 0;


/* ....................... functions and declarations ....................... */
/* local function prototypes - prototype functions local to the module */
static const char *menuLabel(MenuItem m);
static void        renderMenu(void);
static void        showResult(const String &title, const String &line, uint16_t ms);
static void        enrollStatus(const String &s);
static void        onIdle(Keypad::Key k);
static void        onMenu(Keypad::Key k);
static void        onClock(Keypad::Key k);
static void        onEnroll(Keypad::Key k);
static void        onResult(void);

/* namespace - namespace declarations */
namespace App {

/* class functions - Implementation of global functions of the module */

/* global functions - Implementation of global functions of the module */
void begin(void) {
	s_state = State::IDLE;
	s_idleRefresh = 0;
}

void tick(void) {
	Network::supervise();
	Keypad::Key k = Keypad::poll();

	switch (s_state) {
		case State::IDLE:   onIdle(k);   break;
		case State::MENU:   onMenu(k);   break;
		case State::CLOCK:  onClock(k);  break;
		case State::ENROLL: onEnroll(k); break;
		case State::RESULT: onResult();  break;
	}
}

} /* namespace App */

/* local functions - Implementation of local functions of the module */
static const char *menuLabel(MenuItem m) {
	switch (m) {
		case MenuItem::CLOCK_IN:  return "Clock In";
		case MenuItem::CLOCK_OUT: return "Clock Out";
		case MenuItem::ENROLL:    return "Enroll User";
		default:                  return "?";
	}
}

static void renderMenu(void) {
	Display::screen("MENU", String("> ") + menuLabel(s_menuSel),
	                "[Up/Down] move", "[OK] select  [Back]");
}

static void showResult(const String &title, const String &line, uint16_t ms) {
	Display::screen(title, line);
	s_resultUntil = millis() + ms;
	s_state = State::RESULT;
}

static void enrollStatus(const String &s) {
	Display::screen("ENROLL", s);
}

static void onIdle(Keypad::Key k) {
	if (millis() - s_idleRefresh > IDLE_REFRESH_MS) {
		s_idleRefresh = millis();
		Display::idle(Network::isUp(), Network::ip());
	}
	if (k == Keypad::OK) {
		Feedback::key();
		s_menuSel = MenuItem::CLOCK_IN;
		s_state = State::MENU;
		renderMenu();
	}
}

static void onMenu(Keypad::Key k) {
	const uint8_t count = static_cast<uint8_t>(MenuItem::COUNT);
	switch (k) {
		case Keypad::UP:
			Feedback::key();
			s_menuSel = static_cast<MenuItem>(
			    (static_cast<uint8_t>(s_menuSel) + count - 1) % count);
			renderMenu();
			break;
		case Keypad::DOWN:
			Feedback::key();
			s_menuSel = static_cast<MenuItem>(
			    (static_cast<uint8_t>(s_menuSel) + 1) % count);
			renderMenu();
			break;
		case Keypad::BACK:
			Feedback::key();
			s_state = State::IDLE;
			s_idleRefresh = 0;
			break;
		case Keypad::OK:
			Feedback::key();
			if (s_menuSel == MenuItem::ENROLL) {
				s_state = State::ENROLL;
			} else {
				s_clockAction = (s_menuSel == MenuItem::CLOCK_IN)
				                ? "clock_in" : "clock_out";
				s_state = State::CLOCK;
				Display::screen("SCAN", String(menuLabel(s_menuSel)),
				                "Place finger...", "[Back] cancel");
			}
			break;
		default:
			break;
	}
}

static void onClock(Keypad::Key k) {
	if (k == Keypad::BACK) {
		Feedback::key();
		s_state = State::MENU;
		renderMenu();
		return;
	}
	if (!Biometric::isReady()) {
		Feedback::error();
		showResult("ERROR", "Sensor offline", 2000);
		return;
	}

	uint16_t id = 0;
	int r = Biometric::matchOnce(id);
	if (r == Biometric::MATCH) {
		Feedback::success();
		bool sent = Network::sendPunch(id, s_clockAction);
		showResult(sent ? "OK" : "QUEUED",
		           String("ID ") + id + (sent ? " logged" : " (no net)"),
		           1800);
	} else if (r == Biometric::NOT_FOUND) {
		Feedback::error();
		showResult("DENIED", "Not recognized", 1500);
	} else if (r == Biometric::READ_ERROR) {
		Feedback::error();
		showResult("ERROR", "Sensor read err", 1500);
	}
	/* NO_FINGER: remain in CLOCK and keep polling */
}

static void onEnroll(Keypad::Key k) {
	if (k == Keypad::BACK) {
		Feedback::key();
		s_state = State::MENU;
		renderMenu();
		return;
	}

	int id = Biometric::nextFreeId();
	if (id < 0) {
		Feedback::error();
		showResult("ENROLL", "Memory full", 2000);
		return;
	}

	Display::screen("ENROLL", "New ID " + String(id), "Follow prompts");
	delay(600);

	bool ok = Biometric::enroll(static_cast<uint16_t>(id), enrollStatus);
	if (ok) {
		Feedback::success();
	} else {
		Feedback::error();
	}
	showResult(ok ? "ENROLLED" : "FAILED",
	           ok ? ("Saved ID " + String(id)) : String("Try again"), 2200);
}

static void onResult(void) {
	if (millis() >= s_resultUntil) {
		s_state = State::IDLE;
		s_idleRefresh = 0;
	}
}

/* ISR functions - Implementation of local functions of the module */
