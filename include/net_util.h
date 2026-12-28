#pragma once

#include <Arduino.h>
#include <IPAddress.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>

#include "config.h"

// Resolve a hostname with IPv4 (A) first. IPv6 is used only for IPv6 literals
// or when the name has no A record. Prevents ULA-only LANs from hanging on
// AAAA lookups for internet hosts.
bool netResolvePreferIpv4(const char *host, IPAddress &out);

bool netIsIpv6Literal(const char *host);
bool netParseIpv6(const char *text, IPAddress &out);
bool netValidWebUrl(const char *url);
bool netValidIpv6Prefix(int prefix);

class PreferIpv4Client : public WiFiClient {
 public:
  int connect(const char *host, uint16_t port) override;
  int connect(const char *host, uint16_t port, int32_t timeout) override;
};

class PreferIpv4ClientSecure : public WiFiClientSecure {
 public:
  int connect(const char *host, uint16_t port) override;
  int connect(const char *host, uint16_t port, int32_t timeout) override;
};
