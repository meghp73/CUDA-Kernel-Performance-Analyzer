#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>
#include <array>
#include <stdexcept>

static std::string runCommand(const std::string &command) {
  std::array<char, 4096> buffer;
  std::string output;
  FILE *pipe = popen(command.c_str(), "r");
  if (!pipe)
    return std::string();
  while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
    output += buffer.data();
  }
  pclose(pipe);
  return output;
}

static bool contains(const std::string &haystack, const std::string &needle) {
  return haystack.find(needle) != std::string::npos;
}
