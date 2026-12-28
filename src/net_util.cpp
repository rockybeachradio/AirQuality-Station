#include "net_util.h"

#include <Network.h>
#include <ctype.h>
#include <lwip/netdb.h>
#include <string.h>

static bool looksLikeIpv4(const char *host) {
  IPAddress ip;
  return host && ip.fromString(host) && ip.type() == IPv4;
}

bool netIsIpv6Literal(const char *host) {
  if (!host || !host[0]) {
    return false;
  }
  const char *p = host;
  if (*p == '[') {
    p++;
  }
  bool colon = false;
  for (; *p && *p != ']'; p++) {
    if (*p == ':') {
      colon = true;
    } else if (!isxdigit((unsigned char)*p) && *p != '.') {
      return false;
    }
  }
  return colon;
}

bool netParseIpv6(const char *text, IPAddress &out) {
  if (!text || !text[0]) {
    return false;
  }
  char buf[48];
  size_t n = 0;
  const char *p = text;
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  if (*p == '[') {
    p++;
  }
  while (*p && *p != ']' && *p != ' ' && n + 1 < sizeof(buf)) {
    buf[n++] = *p++;
  }
  buf[n] = '\0';
  if (!out.fromString(buf)) {
    return false;
  }
  return out.type() == IPv6;
}

bool netValidIpv6Prefix(int prefix) { return prefix >= 1 && prefix <= 128; }

bool netValidWebUrl(const char *url) {
  if (!url) {
    return false;
  }
  while (*url == ' ' || *url == '\t') {
    url++;
  }
  if (!url[0]) {
    return true;  // empty = unset
  }
  const char *rest = nullptr;
  if (strncmp(url, "https://", 8) == 0) {
    rest = url + 8;
  } else if (strncmp(url, "http://", 7) == 0) {
    rest = url + 7;
  } else {
    return false;
  }
  if (!rest[0] || rest[0] == '/' || rest[0] == ':') {
    return false;
  }
  for (const unsigned char *p = (const unsigned char *)url; *p; p++) {
    if (*p <= 0x20 || *p == '"' || *p == '<' || *p == '>') {
      return false;
    }
  }
  return strlen(url) <= kWebUrlMax;
}

static bool resolveFamily(const char *host, int family, IPAddress &out) {
  struct addrinfo hints;
  struct addrinfo *res = nullptr;
  memset(&hints, 0, sizeof(hints));
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_family = family;
  const int err = lwip_getaddrinfo(host, "0", &hints, &res);
  if (err != 0 || !res) {
    return false;
  }
  bool ok = false;
  if (family == AF_INET && res->ai_family == AF_INET) {
    auto *ipv4 = (struct sockaddr_in *)res->ai_addr;
    out = IPAddress(ipv4->sin_addr.s_addr);
    ok = true;
  } else if (family == AF_INET6 && res->ai_family == AF_INET6) {
    auto *ipv6 = (struct sockaddr_in6 *)res->ai_addr;
    out = IPAddress(IPv6, ipv6->sin6_addr.s6_addr);
    ok = true;
  }
  lwip_freeaddrinfo(res);
  return ok;
}

bool netResolvePreferIpv4(const char *host, IPAddress &out) {
  if (!host || !host[0]) {
    return false;
  }
  char cleaned[80];
  const char *p = host;
  if (*p == '[') {
    p++;
  }
  size_t n = 0;
  while (*p && *p != ']' && n + 1 < sizeof(cleaned)) {
    cleaned[n++] = *p++;
  }
  cleaned[n] = '\0';

  if (looksLikeIpv4(cleaned)) {
    out.fromString(cleaned);
    return true;
  }
  if (netIsIpv6Literal(host) || netIsIpv6Literal(cleaned)) {
    return netParseIpv6(cleaned, out);
  }
  if (resolveFamily(cleaned, AF_INET, out)) {
    return true;
  }
  return resolveFamily(cleaned, AF_INET6, out);
}

int PreferIpv4Client::connect(const char *host, uint16_t port) {
  return connect(host, port, 3000);
}

int PreferIpv4Client::connect(const char *host, uint16_t port, int32_t timeout) {
  IPAddress addr;
  if (!netResolvePreferIpv4(host, addr)) {
    return 0;
  }
  return WiFiClient::connect(addr, port, timeout);
}

int PreferIpv4ClientSecure::connect(const char *host, uint16_t port) {
  return connect(host, port, 15000);
}

int PreferIpv4ClientSecure::connect(const char *host, uint16_t port, int32_t timeout) {
  IPAddress addr;
  if (!netResolvePreferIpv4(host, addr)) {
    return 0;
  }
  (void)timeout;
  // Keep TLS SNI on the original hostname while forcing the IPv4 socket.
  return WiFiClientSecure::connect(addr, port, host, nullptr, nullptr, nullptr);
}
