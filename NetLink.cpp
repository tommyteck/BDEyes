// =====================================================================
//  BD Eyes - NetLink.cpp
// =====================================================================
#include "NetLink.h"
#include "Config.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <esp_mac.h>
#if CONTROLLER_HAS_ETHERNET
  #include <ETH.h>
  #include <SPI.h>
#endif

enum LinkState : uint8_t { LINK_NONE, LINK_ETHERNET, LINK_WIFI, LINK_SETUP_AP };

static LinkState linkState = LINK_NONE;
static uint16_t  linkGeneration = 0;
static DNSServer captiveDns;
static String    deviceHostname;
static String    accessPointName;
static String    savedSsid;
static String    savedPassword;
static bool      wifiJoinPending = false;    // WiFi started, waiting for an address
static bool      useStaticIp = false;
static IPAddress staticAddress, staticSubnet, staticGateway, staticDns;

// Joining WiFi from the setup access point (AP and station together, so the
// phone or laptop doing the setup stays connected while the board tries)
static const uint32_t SETUP_RETRY_MS = 60000;      // saved network retried this often in setup mode
static bool      setupJoinActive = false;
static uint32_t  setupJoinStartedMs = 0;
static uint32_t  nextSetupRetryMs = 0;
static volatile uint8_t lastDisconnectReason = 0;  // from the WiFi driver's disconnect event
static String    joinProblem;                       // why the last join failed, for the web page

static volatile bool ethernetLinkUp = false;
static volatile bool ethernetHasIp = false;

#if CONTROLLER_HAS_ETHERNET
static void onNetworkEvent(arduino_event_id_t networkEvent, arduino_event_info_t eventInfo) {
  (void)eventInfo;
  switch (networkEvent) {
    case ARDUINO_EVENT_ETH_START:        ETH.setHostname(deviceHostname.c_str()); break;
    case ARDUINO_EVENT_ETH_CONNECTED:    ethernetLinkUp = true; break;
    case ARDUINO_EVENT_ETH_GOT_IP:       ethernetHasIp = true; break;
    case ARDUINO_EVENT_ETH_LOST_IP:      ethernetHasIp = false; break;
    case ARDUINO_EVENT_ETH_DISCONNECTED: ethernetLinkUp = false; ethernetHasIp = false; break;
    case ARDUINO_EVENT_ETH_STOP:         ethernetLinkUp = false; ethernetHasIp = false; break;
    default: break;
  }
}
#endif

// With a static address there's no DHCP: a cable link alone makes Ethernet usable
static bool ethernetReady() {
  return ethernetHasIp || (useStaticIp && ethernetLinkUp);
}

// Reasons the board causes itself (leaving to start a new join, or giving up):
// they say nothing about why the network didn't accept it, so they're not kept
static bool selfCausedReason(uint8_t reasonCode) {
  return reasonCode == 3 /* AUTH_LEAVE */ || reasonCode == 8 /* ASSOC_LEAVE */ || reasonCode == 36 /* STA_LEAVING */;
}

static void onWifiDisconnected(arduino_event_id_t networkEvent, arduino_event_info_t eventInfo) {
  (void)networkEvent;
  uint8_t reasonCode = eventInfo.wifi_sta_disconnected.reason;
  if (selfCausedReason(reasonCode)) return;
  lastDisconnectReason = reasonCode;
  Serial.printf("[Net] WiFi refused, reason %u\n", reasonCode);
}

static const char* securityName(int authMode) {
  switch (authMode) {
    case WIFI_AUTH_OPEN:          return "open";
    case WIFI_AUTH_WEP:           return "WEP";
    case WIFI_AUTH_WPA_PSK:       return "WPA";
    case WIFI_AUTH_WPA2_PSK:      return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:  return "WPA/WPA2";
    case WIFI_AUTH_WPA3_PSK:      return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    default:                      return "enterprise or other";
  }
}

// After a failed join: can the board see the network at all, how strongly,
// and with which security? (a few seconds' scan)
static String describeSavedNetwork() {
  int16_t networkCount = WiFi.scanNetworks(false);
  String description = "not seen in a WiFi scan";
  int32_t bestSignal = -1000;
  for (int16_t networkIndex = 0; networkIndex < networkCount; networkIndex++) {
    if (WiFi.SSID(networkIndex) != savedSsid || WiFi.RSSI(networkIndex) <= bestSignal) continue;
    bestSignal = WiFi.RSSI(networkIndex);
    description = "seen on channel " + String(WiFi.channel(networkIndex)) + ", signal " + String(bestSignal) +
                  " dBm, " + securityName(WiFi.encryptionType(networkIndex));
  }
  WiFi.scanDelete();
  return description;
}

// The WiFi driver's reason for a failed join, in words
static String joinProblemText(uint8_t reasonCode) {
  switch (reasonCode) {
    case 0:   return "the network never answered";
    case WIFI_REASON_NO_AP_FOUND:
    case 210: case 211: case 212:
              return "network not found (it must be a 2.4 GHz network, in range)";
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case 2:   return "the password was not accepted";
    case WIFI_REASON_ASSOC_FAIL:
              return "the network refused the connection";
    default:  return "could not join (WiFi reason " + String(reasonCode) + ")";
  }
}

static void restartMdns() {
  MDNS.end();
  if (MDNS.begin(deviceHostname.c_str())) MDNS.addService("http", "tcp", 80);
}

static void stopSetupAp() {
  captiveDns.stop();
  WiFi.softAPdisconnect(true);
}

static void changeState(LinkState newState) {
  linkState = newState;
  linkGeneration++;
  if (newState == LINK_ETHERNET || newState == LINK_WIFI) restartMdns();
  Serial.printf("[Net] %s  %s\n", NetLink::interfaceName().c_str(), NetLink::localIp().toString().c_str());
}

static void useEthernet() {
  if (linkState == LINK_SETUP_AP) stopSetupAp();
  wifiJoinPending = false;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  changeState(LINK_ETHERNET);
}

static void startWifiJoin() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(deviceHostname.c_str());
  if (useStaticIp) WiFi.config(staticAddress, staticGateway, staticSubnet, staticDns);
  WiFi.begin(savedSsid.c_str(), savedPassword.c_str());
  wifiJoinPending = true;
}

// With a saved network the station side stays available, so the board keeps
// trying that network in the background (see handle) and leaves setup mode
// on its own once it joins.
static void startSetupAp() {
  WiFi.disconnect(true);
  WiFi.mode(savedSsid.isEmpty() ? WIFI_AP : WIFI_AP_STA);
  WiFi.softAP(accessPointName.c_str(), SETUP_AP_PASSWORD);
  delay(100);
  captiveDns.start(53, "*", WiFi.softAPIP());
  wifiJoinPending = false;
  setupJoinActive = false;
  nextSetupRetryMs = millis() + SETUP_RETRY_MS;
  changeState(LINK_SETUP_AP);
}

// Setup mode: try the saved network now and then, and leave setup mode when it joins
static void handleSetupJoin() {
  if (savedSsid.isEmpty()) return;
  uint32_t nowMs = millis();
  if (!setupJoinActive) {
    if ((int32_t)(nowMs - nextSetupRetryMs) < 0) return;
    lastDisconnectReason = 0;
    if (useStaticIp) WiFi.config(staticAddress, staticGateway, staticSubnet, staticDns);
    WiFi.begin(savedSsid.c_str(), savedPassword.c_str());
    setupJoinActive = true;
    setupJoinStartedMs = nowMs;
    Serial.printf("[Net] Setup mode: trying %s\n", savedSsid.c_str());
    return;
  }
  if (WiFi.status() == WL_CONNECTED) {
    setupJoinActive = false;
    joinProblem = "";
    stopSetupAp();                 // the access point closes; the station connection stays
    WiFi.setSleep(false);
    changeState(LINK_WIFI);
    return;
  }
  if (nowMs - setupJoinStartedMs >= WIFI_CONNECT_TIMEOUT_MS) {
    Serial.printf("[Net] Join timed out, WiFi status %d\n", (int)WiFi.status());
    WiFi.disconnect(false);        // stop trying for now; the access point stays up
    joinProblem = joinProblemText(lastDisconnectReason) + " (" + describeSavedNetwork() + ")";
    Serial.printf("[Net] Could not join %s: %s\n", savedSsid.c_str(), joinProblem.c_str());
    setupJoinActive = false;
    nextSetupRetryMs = nowMs + SETUP_RETRY_MS;
  }
}

void NetLink::begin(const FrameSettings& settings, const char* hostname, const char* apName) {
  WiFi.onEvent(onWifiDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  deviceHostname = hostname;
  accessPointName = apName;
  savedSsid = settings.wifiSsid;
  savedPassword = settings.wifiPassword;

  // Static addressing only when every required field is a valid address
  useStaticIp = settings.staticIp &&
                staticAddress.fromString(settings.ipAddress) &&
                staticSubnet.fromString(settings.subnetMask) &&
                staticGateway.fromString(settings.gatewayAddress);
  if (useStaticIp && !staticDns.fromString(settings.dnsAddress)) staticDns = staticGateway;
  if (settings.staticIp && !useStaticIp) Serial.println("[Net] Static IP settings incomplete - using DHCP");

#if CONTROLLER_HAS_ETHERNET
  Network.onEvent(onNetworkEvent);
  SPI.begin(ETH_SPI_SCK, ETH_SPI_MISO, ETH_SPI_MOSI);
  if (ETH.begin(ETH_PHY_W5500, 1, ETH_SPI_CS, ETH_INT_PIN, ETH_RST_PIN, SPI, ETH_SPI_MHZ)) {
    if (useStaticIp) ETH.config(staticAddress, staticGateway, staticSubnet, staticDns);
    // Wait briefly for a cable link; if one comes up, wait for DHCP too
    uint32_t startMs = millis();
    while (!ethernetLinkUp && millis() - startMs < ETH_LINK_WAIT_MS) delay(50);
    startMs = millis();
    while (ethernetLinkUp && !ethernetReady() && millis() - startMs < ETH_DHCP_WAIT_MS) delay(50);
  } else {
    Serial.println("[Net] W5500 Ethernet did not start");
  }
  if (ethernetReady()) {
    useEthernet();
    return;
  }
#endif

  if (!savedSsid.isEmpty()) {
    lastDisconnectReason = 0;
    startWifiJoin();
    uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startMs < WIFI_CONNECT_TIMEOUT_MS) {
      delay(250);
      if (ethernetReady()) { useEthernet(); return; }   // cable plugged in meanwhile
    }
  }
  if (WiFi.status() == WL_CONNECTED) {
    wifiJoinPending = false;
    WiFi.setSleep(false);   // needed for smooth sync and AES67 multicast
    changeState(LINK_WIFI);
  } else {
    if (!savedSsid.isEmpty()) {
      Serial.printf("[Net] Join timed out, WiFi status %d\n", (int)WiFi.status());
      WiFi.disconnect(false);
      joinProblem = joinProblemText(lastDisconnectReason) + " (" + describeSavedNetwork() + ")";
      Serial.printf("[Net] Could not join %s: %s\n", savedSsid.c_str(), joinProblem.c_str());
    }
    startSetupAp();
  }
}

// New WiFi details saved from the setup page: try them straight away, no reboot
bool NetLink::joinNow(const String& ssid, const String& password) {
  savedSsid = ssid;
  savedPassword = password;
  joinProblem = "";
  if (linkState != LINK_SETUP_AP || savedSsid.isEmpty()) return false;
  WiFi.disconnect(false);
  WiFi.mode(WIFI_AP_STA);
  setupJoinActive = false;
  nextSetupRetryMs = millis();     // handle() starts the join on its next pass
  return true;
}

bool NetLink::joining() { return setupJoinActive || wifiJoinPending; }
String NetLink::wifiProblem() { return joinProblem; }

void NetLink::handle() {
  if (linkState == LINK_SETUP_AP) {
    captiveDns.processNextRequest();
    handleSetupJoin();
    if (linkState != LINK_SETUP_AP) return;   // joined WiFi just now
  }

#if CONTROLLER_HAS_ETHERNET
  // Cable plugged in (and addressed): move to Ethernet
  if (linkState != LINK_ETHERNET && ethernetReady()) {
    useEthernet();
    return;
  }
  // Cable pulled: fall back to WiFi (or the setup AP if no WiFi is saved)
  if (linkState == LINK_ETHERNET && !ethernetReady()) {
    Serial.println("[Net] Ethernet lost");
    if (savedSsid.isEmpty()) {
      startSetupAp();
    } else {
      startWifiJoin();
      changeState(LINK_NONE);
    }
    return;
  }
#endif

  // WiFi join started after boot (Ethernet fallback) has finished
  if (wifiJoinPending && WiFi.status() == WL_CONNECTED) {
    wifiJoinPending = false;
    WiFi.setSleep(false);
    changeState(LINK_WIFI);
  }
}

bool NetLink::usingEthernet() { return linkState == LINK_ETHERNET; }
bool NetLink::setupAp() { return linkState == LINK_SETUP_AP; }
bool NetLink::connected() { return linkState == LINK_ETHERNET || linkState == LINK_WIFI; }

IPAddress NetLink::localIp() {
#if CONTROLLER_HAS_ETHERNET
  if (linkState == LINK_ETHERNET) return ETH.localIP();
#endif
  if (linkState == LINK_SETUP_AP) return WiFi.softAPIP();
  return WiFi.localIP();
}

String NetLink::interfaceName() {
  switch (linkState) {
    case LINK_ETHERNET: return "Ethernet";
    case LINK_WIFI:     return "WiFi";
    case LINK_SETUP_AP: return "Setup AP";
    default:            return "Connecting";
  }
}

int NetLink::linkSpeedMbps() {
#if CONTROLLER_HAS_ETHERNET
  if (linkState == LINK_ETHERNET) return ETH.linkSpeed();
#endif
  return 0;
}

bool NetLink::hasEthernetHardware() { return CONTROLLER_HAS_ETHERNET; }
bool NetLink::ethernetLinked() { return ethernetLinkUp; }

String NetLink::macText() {
#if CONTROLLER_HAS_ETHERNET
  if (linkState == LINK_ETHERNET) return ETH.macAddress();
#endif
  // Read from the chip, so it is right even while only the setup access point
  // runs (WiFi.macAddress() reads all zeros until the station side has started)
  uint8_t macBytes[6] = { 0 };
  esp_read_mac(macBytes, ESP_MAC_WIFI_STA);
  char macBuffer[18];
  snprintf(macBuffer, sizeof(macBuffer), "%02X:%02X:%02X:%02X:%02X:%02X",
           macBytes[0], macBytes[1], macBytes[2], macBytes[3], macBytes[4], macBytes[5]);
  return String(macBuffer);
}

uint16_t NetLink::generation() { return linkGeneration; }

bool NetLink::staticAddressing() { return useStaticIp; }

IPAddress NetLink::subnetMask() {
#if CONTROLLER_HAS_ETHERNET
  if (linkState == LINK_ETHERNET) return ETH.subnetMask();
#endif
  return WiFi.subnetMask();
}

IPAddress NetLink::gatewayIp() {
#if CONTROLLER_HAS_ETHERNET
  if (linkState == LINK_ETHERNET) return ETH.gatewayIP();
#endif
  return WiFi.gatewayIP();
}
