// =====================================================================
//  BD Eyes - NetLink.h
//  Network connection, DMXinator style:
//    Ethernet cable linked (boards with Ethernet)  -> Ethernet, WiFi off
//    no Ethernet link                               -> joins saved WiFi
//    no link and no WiFi at start-up                -> setup access point,
//                                                      still retrying the saved WiFi
//  Switches live when the cable is plugged in or pulled.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <IPAddress.h>
#include "Settings.h"

namespace NetLink {
  void begin(const FrameSettings& settings, const char* hostname, const char* apName);
  void handle();                 // call every loop()

  bool usingEthernet();
  bool setupAp();                // running the setup access point
  bool connected();              // has an address on Ethernet or WiFi
  IPAddress localIp();
  String interfaceName();        // "Ethernet", "WiFi" or "Setup AP"
  int  linkSpeedMbps();          // Ethernet only, else 0
  bool hasEthernetHardware();
  bool ethernetLinked();         // cable link present (even if on WiFi)
  String macText();              // MAC of the interface in use
  bool staticAddressing();       // static IP in use (else DHCP)
  IPAddress subnetMask();
  IPAddress gatewayIp();

  // Bumps every time the interface or address changes, so users of the
  // network (AES67 receiver, panel address text) can refresh.
  uint16_t generation();

  // Setup mode: try newly saved WiFi details at once (true if a join started).
  // The setup access point stays up until the join succeeds.
  bool joinNow(const String& ssid, const String& password);
  bool joining();                // a WiFi join is in progress
  String wifiProblem();          // why the last join failed ("" if it didn't)
}
