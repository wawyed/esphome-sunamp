#pragma once

// Parses one line of the Sunamp controller's serial output. Standard library only, so it can be
// tested on a PC.
//
//   HP58-SG V12.2.0 0/0/0 F:0, TS: 57.50, 62.25, 64.75, err: 0, ..., SOC: 4, CHG: 0, ...

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace esphome {
namespace serial {

inline std::string sunamp_trim(const std::string &s) {
  const char *spaces = " \t\r\n";
  const size_t start = s.find_first_not_of(spaces);
  if (start == std::string::npos)
    return "";
  return s.substr(start, s.find_last_not_of(spaces) - start + 1);
}

inline std::vector<std::string> sunamp_split(const std::string &s, char delimiter) {
  std::vector<std::string> parts;
  size_t start = 0, end;
  while ((end = s.find(delimiter, start)) != std::string::npos) {
    parts.push_back(sunamp_trim(s.substr(start, end - start)));
    start = end + 1;
  }
  parts.push_back(sunamp_trim(s.substr(start)));
  return parts;
}

// Stores the value only if the whole text is a finite number, so a damaged value is never read as 0.
inline void sunamp_add(std::map<std::string, float> &out, const std::string &name, const std::string &text) {
  if (text.empty())
    return;
  char *end = nullptr;
  const float value = std::strtof(text.c_str(), &end);
  if (end != text.c_str() + text.size() || !std::isfinite(value))
    return;
  out[name] = value;
}

// Fills `out` with the values in the line. Returns false, with `out` empty, if the line is not a
// whole Sunamp line.
inline bool parse_sunamp_line(const std::string &line, std::map<std::string, float> &out) {
  out.clear();
  const std::vector<std::string> fields = sunamp_split(line, ',');
  if (fields.size() < 4)
    return false;

  // The temperatures start with "TS: <temp1>"; temp2 and temp3 follow without names. Requiring the
  // name rejects lines whose beginning was lost.
  const std::vector<std::string> first = sunamp_split(fields[1], ':');
  if (first.size() != 2 || first[0] != "TS")
    return false;

  sunamp_add(out, "temp1", first[1]);
  sunamp_add(out, "temp2", fields[2]);
  sunamp_add(out, "temp3", fields[3]);
  if (out.size() == 3)
    out["tempAvg"] = (out["temp1"] + out["temp2"] + out["temp3"]) / 3;

  for (size_t i = 4; i < fields.size(); i++) {
    const std::vector<std::string> pair = sunamp_split(fields[i], ':');
    if (pair.size() == 2 && !pair[0].empty())
      sunamp_add(out, pair[0], pair[1]);
  }
  return true;
}

}  // namespace serial
}  // namespace esphome
