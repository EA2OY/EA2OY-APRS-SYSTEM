// Arduino de mentira para compilar en el PC el codigo REAL del nodo (ver prueba_remoto.py).
#pragma once
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <algorithm>
#include "nrf.h"
#include <time.h>
inline struct tm *gmtime_r(const time_t *t, struct tm *o) { return gmtime_s(o, t) == 0 ? o : nullptr; }
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define F(x) x
#define INPUT_PULLUP 2
#define INPUT 0
#define OUTPUT 1
#define HIGH 1
#define LOW 0
#define LED_BUILTIN 0
typedef uint8_t byte;
inline void pinMode(int, int) {}
int leePin(uint32_t);
inline int digitalRead(uint32_t p) { return leePin(p); }
inline void digitalWrite(int, int) {}
extern uint32_t gReloj;
inline uint32_t millis() { return gReloj; }
inline uint32_t micros() { return gReloj * 1000; }
inline void delay(uint32_t ms) { gReloj += ms; }
inline void yield() {}
inline void randomSeed(uint32_t) {}
inline long random(long a, long b) { return a + rand() % (b - a); }
inline long random(long b) { return rand() % b; }
void enterUf2Dfu();
uint32_t readResetReason();
class String {
 public:
  String(const char *s = "") : s_(s ? s : "") {}
  String(const std::string &s) : s_(s) {}
  explicit String(char c) : s_(1, c) {}
  explicit String(int v) : s_(std::to_string(v)) {}
  explicit String(unsigned v) : s_(std::to_string(v)) {}
  explicit String(long v) : s_(std::to_string(v)) {}
  explicit String(unsigned long v) : s_(std::to_string(v)) {}
  explicit String(double v, int d = 2) { char b[40]; snprintf(b, sizeof b, "%.*f", d, v); s_ = b; }
  unsigned length() const { return (unsigned)s_.size(); }
  const char *c_str() const { return s_.c_str(); }
  bool reserve(unsigned) { return true; }
  char operator[](unsigned i) const { return i < s_.size() ? s_[i] : 0; }
  char charAt(unsigned i) const { return (*this)[i]; }
  int indexOf(char c, unsigned f = 0) const { return pos(s_.find(c, f)); }
  int indexOf(const String &t, unsigned f = 0) const { return pos(s_.find(t.s_, f)); }
  int lastIndexOf(char c) const { return pos(s_.rfind(c)); }
  String substring(int a) const { return substring(a, (int)s_.size()); }
  String substring(int a, int b) const {
    if (a > b) std::swap(a, b);
    if (a < 0 || a >= (int)s_.size()) return String();
    if (b > (int)s_.size()) b = (int)s_.size();
    return String(s_.substr(a, b - a));
  }
  void trim() {
    size_t a = 0, b = s_.size();
    while (a < b && isspace((unsigned char)s_[a])) a++;
    while (b > a && isspace((unsigned char)s_[b - 1])) b--;
    s_ = s_.substr(a, b - a);
  }
  void toUpperCase() { for (char &c : s_) c = (char)toupper(c); }
  void toLowerCase() { for (char &c : s_) c = (char)tolower(c); }
  bool startsWith(const String &p) const { return s_.compare(0, p.s_.size(), p.s_) == 0; }
  bool endsWith(const String &p) const {
    return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0;
  }
  void remove(int i, int n = 1 << 30) { if (i < (int)s_.size()) s_.erase(i, n); }
  void replace(const String &a, const String &b) {
    for (size_t i = 0; (i = s_.find(a.s_, i)) != std::string::npos; i += b.s_.size())
      s_.replace(i, a.s_.size(), b.s_);
  }
  long toInt() const { return atol(s_.c_str()); }
  float toFloat() const { return (float)atof(s_.c_str()); }
  bool concat(const char *t) { s_ += t; return true; }
  bool concat(const char *t, size_t n) { s_.append(t, n); return true; }
  bool concat(char c) { s_ += c; return true; }
  String &operator+=(const String &t) { s_ += t.s_; return *this; }
  String &operator+=(const char *t) { s_ += t; return *this; }
  String &operator+=(char c) { s_ += c; return *this; }
  bool operator==(const String &t) const { return s_ == t.s_; }
  bool operator!=(const String &t) const { return s_ != t.s_; }
  bool operator==(const char *t) const { return s_ == t; }
  bool operator!=(const char *t) const { return s_ != t; }
 private:
  static int pos(size_t p) { return p == std::string::npos ? -1 : (int)p; }
  std::string s_;
};
inline String operator+(const String &a, const String &b) { String r = a; r += b; return r; }
inline String operator+(const String &a, const char *b) { String r = a; r += b; return r; }
inline String operator+(const char *a, const String &b) { String r = a; r += b; return r; }
inline String operator+(const String &a, char b) { String r = a; r += b; return r; }
class Stream {
 public:
  virtual ~Stream() {}
  virtual size_t write(uint8_t) { return 1; }
  virtual size_t write(const uint8_t *, size_t n) { return n; }
  virtual int available() { return 0; }
  virtual int read() { return -1; }
  virtual int peek() { return -1; }
  virtual void flush() {}
  void begin(long) {}
  void end() {}
  template <class... T> void printf(const char *, T...) {}
  template <class T> void print(T) {}
  template <class T> void print(T, int) {}
  template <class T> void println(T) {}
  void println() {}
  explicit operator bool() const { return true; }
};
extern Stream Serial;
