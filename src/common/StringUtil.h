#pragma once

#include <string>
#include <vector>

namespace util {

std::string trim(const std::string& s);
std::vector<std::string> split(const std::string& s, char sep, bool keepEmpty = false);
std::string join(const std::vector<std::string>& parts, const std::string& sep);
std::string toLower(std::string s);
bool iequals(const std::string& a, const std::string& b);
bool containsIgnoreCase(const std::string& hay, const std::string& needle);

std::string csvEscape(const std::string& field);
std::vector<std::string> csvSplit(const std::string& line);

std::string formatDouble(double value, int precision = 2);
bool tryParseInt(const std::string& s, int& out);
bool tryParseDouble(const std::string& s, double& out);

int displayWidth(const std::string& s);
std::string padRight(const std::string& s, int width);
std::string padLeft(const std::string& s, int width);
std::string repeat(const std::string& s, int n);

std::string nowString(const char* format = "%Y-%m-%d %H:%M:%S");
std::string timestampForFile();

}  // namespace util
