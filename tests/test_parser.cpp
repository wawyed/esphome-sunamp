// Tests for the Sunamp line parser. Runs on a PC: no ESPHome needed.
//   g++ -std=c++17 -Wall -Wextra -Werror tests/test_parser.cpp -o test_parser && ./test_parser
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

#include "../components/sunamp/sunamp_parser.h"

using Values = std::map<std::string, float>;
using esphome::serial::parse_sunamp_line;

static const std::string GOOD =
    "HP58-SG V12.2.0 0/0/0 F:0, TS: 57.50, 62.25, 64.75, err: 0, SOHT: 0, ELCD: 1, extD: 0, "
    "SOC: 4, CHG: 0, DC_R1: 0, DC_R2: 0, RLY: 0, RLY1: 0, CL: 0, L3: 0, DSR: 0";

static bool near(float a, float b) { return std::fabs(a - b) < 0.001f; }

static void check_good(const std::string &line) {
  Values v;
  assert(parse_sunamp_line(line, v));
  assert(near(v.at("temp1"), 57.50f));
  assert(near(v.at("temp2"), 62.25f));
  assert(near(v.at("temp3"), 64.75f));
  assert(near(v.at("tempAvg"), 61.50f));
  assert(near(v.at("SOC"), 4));
  assert(near(v.at("CHG"), 0));
  assert(near(v.at("DSR"), 0));
}

static void check_rejected(const std::string &line) {
  Values v{{"stale", 1}};
  assert(!parse_sunamp_line(line, v));
  assert(v.empty());
}

int main() {
  check_good(GOOD);
  check_good(GOOD + "\r");
  check_good("  HP58-SG V12.2.0 0/0/0 F:0 ,TS:57.50 ,  62.25,64.75 , SOC:4 ,CHG: 0,DSR :0 \r");

  check_rejected("");
  check_rejected("hello");
  check_rejected("a, TS: 1, 2");
  // the ESP32 started in the middle of a line
  check_rejected("7.50, 62.25, 64.75, err: 0, SOC: 4");
  // only the tail of an overlong line is left
  check_rejected("OC: 4, CHG: 0, DC_R1: 0, DC_R2: 0, RLY: 0");

  Values v;
  assert(parse_sunamp_line("x, TS: 5x.1, 62.25, 64.75, SOC: 4", v));
  assert(v.count("temp1") == 0);
  assert(v.count("tempAvg") == 0);
  assert(near(v.at("temp2"), 62.25f));
  assert(near(v.at("SOC"), 4));

  assert(parse_sunamp_line("x, TS: nan, inf, , SOC: , CHG: 1", v));
  assert(v.size() == 1);
  assert(near(v.at("CHG"), 1));

  assert(parse_sunamp_line("x, TS: -1.5, 2, 3", v));
  assert(near(v.at("temp1"), -1.5f));

  // another controller version: unknown fields kept, missing ones simply absent
  assert(parse_sunamp_line("x, TS: 1, 2, 3, NEW: 7, junk, a:b:c", v));
  assert(near(v.at("NEW"), 7));
  assert(v.count("SOC") == 0);
  assert(v.count("junk") == 0);
  assert(v.count("a") == 0);

  std::puts("parser tests passed");
  return 0;
}
