/*!
 * \addtogroup	Network
 * \brief		Implementation of the Network module
 * \details		Wraps ESP8266WiFi and ESP8266HTTPClient. The JSON payload is
 *				assembled by hand (no ArduinoJson dependency) to keep the
 *				footprint small. sendPunch() fails fast when the link is down so
 *				the caller can surface an offline result.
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
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>

/* #include "h of modulus" - project specific includes */
#include "Network.h"
#include "../Config/Config.h"

/* #define - Define local to single module */
#define RECONNECT_INTERVAL_MS  5000

/* .......................... types and variables .......................... */
/* class - Types local to the single module */

/* typedef - Types local to the single module */

/* global var - Global variable declarations */

/* static local var - Declaration of local variables to the module */
static WiFiClient s_client;
static uint32_t   s_lastReconnect = 0;


/* ....................... functions and declarations ....................... */
/* local function prototypes - prototype functions local to the module */
static const char *statusName(int s);
static void        scanAndReport(void);

/* namespace - namespace declarations */
namespace Network {

/* class functions - Implementation of global functions of the module */

/* global functions - Implementation of global functions of the module */
void begin(void) {
	WiFi.mode(WIFI_STA);
	WiFi.persistent(false);
	WiFi.setAutoReconnect(true);

	/* Diagnostic: list visible 2.4 GHz networks and flag our target SSID. */
	scanAndReport();

	Serial.printf("[WiFi] connecting to \"%s\" ...\n", WIFI_SSID);
	WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

	for (uint8_t i = 0; i < WIFI_MAX_RETRY && WiFi.status() != WL_CONNECTED; i++) {
		delay(WIFI_RETRY_MS);
		Serial.printf("  attempt %u/%u  status=%s\n",
		              (unsigned)(i + 1), (unsigned)WIFI_MAX_RETRY,
		              statusName(WiFi.status()));
	}

	if (WiFi.status() == WL_CONNECTED) {
		Serial.printf("[WiFi] connected, IP=%s\n", WiFi.localIP().toString().c_str());
	} else {
		Serial.printf("[WiFi] FAILED, last status=%s\n", statusName(WiFi.status()));
	}
}

bool isUp(void) {
	return WiFi.status() == WL_CONNECTED;
}

String ip(void) {
	return isUp() ? WiFi.localIP().toString() : String("");
}

void supervise(void) {
	if (isUp()) {
		return;
	}
	uint32_t now = millis();
	if (now - s_lastReconnect > RECONNECT_INTERVAL_MS) {
		s_lastReconnect = now;
		WiFi.reconnect();
	}
}

bool sendPunch(uint16_t fingerprintId, const char *action) {
	if (!isUp()) {
		return false;
	}

	HTTPClient http;
	String url = String("http://") + SERVER_HOST + ":" + SERVER_PORT + SERVER_PATH;
	if (!http.begin(s_client, url)) {
		return false;
	}

	http.addHeader("Content-Type", "application/json");
	http.setTimeout(4000);

	String body = String("{\"device_id\":\"") + DEVICE_ID +
	              "\",\"fingerprint_ID\":" + fingerprintId +
	              ",\"action\":\"" + action + "\"}";

	int code = http.POST(body);
	http.end();

	return (code >= 200 && code < 300);
}

} /* namespace Network */

/* local functions - Implementation of local functions of the module */

/*! \brief Human-readable name for a wl_status_t value. */
static const char *statusName(int s) {
	switch (s) {
		case WL_IDLE_STATUS:     return "IDLE";
		case WL_NO_SSID_AVAIL:   return "NO_SSID_AVAIL (not found / wrong name / 5GHz)";
		case WL_SCAN_COMPLETED:  return "SCAN_COMPLETED";
		case WL_CONNECTED:       return "CONNECTED";
		case WL_CONNECT_FAILED:  return "CONNECT_FAILED (wrong password?)";
		case WL_CONNECTION_LOST: return "CONNECTION_LOST";
		case WL_DISCONNECTED:    return "DISCONNECTED";
		default:                 return "UNKNOWN";
	}
}

/*! \brief Scan 2.4 GHz networks and report whether WIFI_SSID is visible. */
static void scanAndReport(void) {
	Serial.println(F("[WiFi] scanning 2.4 GHz networks..."));
	int n = WiFi.scanNetworks();
	if (n <= 0) {
		Serial.println(F("[WiFi]  no networks found (check antenna / 2.4 GHz)"));
		return;
	}

	bool targetSeen = false;
	for (int i = 0; i < n; i++) {
		String ssid = WiFi.SSID(i);
		bool isTarget = (ssid == String(WIFI_SSID));
		if (isTarget) targetSeen = true;
		Serial.printf("  %2d: %-24s rssi=%d ch=%d %s%s\n",
		              i,
		              ssid.c_str(),
		              WiFi.RSSI(i),
		              WiFi.channel(i),
		              (WiFi.encryptionType(i) == ENC_TYPE_NONE) ? "OPEN" : "SECURED",
		              isTarget ? "  <== target" : "");

		/* If the name looks like our target, dump exact bytes so any hidden /
		 * trailing characters become visible (helps diagnose SSID mismatch). */
		if (ssid.startsWith("KEYHAN")) {
			Serial.printf("      bytes(len=%u):", (unsigned)ssid.length());
			for (size_t b = 0; b < ssid.length(); b++) {
				Serial.printf(" %02X", (uint8_t)ssid[b]);
			}
			Serial.println();
		}
	}
	Serial.printf("[WiFi] target \"%s\" %s\n",
	              WIFI_SSID,
	              targetSeen ? "is VISIBLE" : "NOT visible (likely 5GHz only, hidden, or out of range)");
	WiFi.scanDelete();
}

/* ISR functions - Implementation of local functions of the module */
