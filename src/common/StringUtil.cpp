#include "common/StringUtil.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <sstream>

namespace util {

std::string trim(const std::string& s)
{
    size_t begin = 0;
    size_t end = s.size();
    while (begin < end && (unsigned char)s[begin] <= ' ') ++begin;
    while (end > begin && (unsigned char)s[end - 1] <= ' ') --end;
    return s.substr(begin, end - begin);
}

std::vector<std::string> split(const std::string& s, char sep, bool keepEmpty)
{
    std::vector<std::string> parts;
    std::string current;
    for (char c : s) {
        if (c == sep) {
            if (keepEmpty || !current.empty()) parts.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    if (keepEmpty || !current.empty()) parts.push_back(current);
    return parts;
}

std::string join(const std::vector<std::string>& parts, const std::string& sep)
{
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}

std::string toLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

bool iequals(const std::string& a, const std::string& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
    }
    return true;
}

bool containsIgnoreCase(const std::string& hay, const std::string& needle)
{
    if (needle.empty()) return true;
    return toLower(hay).find(toLower(needle)) != std::string::npos;
}

std::string csvEscape(const std::string& field)
{
    if (field.find_first_of(",\"\n\r") == std::string::npos) return field;
    std::string out = "\"";
    for (char c : field) {
        if (c == '"') out += "\"\"";
        else out.push_back(c);
    }
    out += "\"";
    return out;
}

std::vector<std::string> csvSplit(const std::string& line)
{
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(c);
            }
        } else if (c == '"') {
            inQuotes = true;
        } else if (c == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    fields.push_back(current);
    return fields;
}

std::string formatDouble(double value, int precision)
{
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(precision);
    oss << value;
    return oss.str();
}

bool tryParseInt(const std::string& s, int& out)
{
    std::string t = trim(s);
    if (t.empty()) return false;
    try {
        size_t pos = 0;
        int v = std::stoi(t, &pos);
        if (pos != t.size()) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

bool tryParseDouble(const std::string& s, double& out)
{
    std::string t = trim(s);
    if (t.empty()) return false;
    try {
        size_t pos = 0;
        double v = std::stod(t, &pos);
        if (pos != t.size() || !std::isfinite(v)) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

int displayWidth(const std::string& s)
{
    int width = 0;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        int bytes = 1;
        if ((c & 0x80) == 0) bytes = 1;
        else if ((c & 0xE0) == 0xC0) bytes = 2;
        else if ((c & 0xF0) == 0xE0) bytes = 3;
        else if ((c & 0xF8) == 0xF0) bytes = 4;
        width += (bytes == 1) ? 1 : 2;
        i += bytes;
    }
    return width;
}

std::string padRight(const std::string& s, int width)
{
    int w = displayWidth(s);
    if (w >= width) return s;
    return s + std::string(width - w, ' ');
}

std::string padLeft(const std::string& s, int width)
{
    int w = displayWidth(s);
    if (w >= width) return s;
    return std::string(width - w, ' ') + s;
}

std::string repeat(const std::string& s, int n)
{
    std::string out;
    for (int i = 0; i < n; ++i) out += s;
    return out;
}

std::string nowString(const char* format)
{
    std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_s(&tm, &t);
    char buf[64] = {0};
    std::strftime(buf, sizeof(buf), format, &tm);
    return std::string(buf);
}

std::string timestampForFile()
{
    return nowString("%Y%m%d_%H%M%S");
}

}  // namespace util
