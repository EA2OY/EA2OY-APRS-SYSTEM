#pragma once
struct MDNSFalso { bool begin(const char *n) { printf("MDNS %s\n", n); fflush(stdout); return true; } void end() {} void addService(const char *, const char *, int) {} };
inline MDNSFalso MDNS;
