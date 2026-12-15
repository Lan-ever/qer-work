#include "service/LogService.h"

#include "common/StringUtil.h"

#include <algorithm>
#include <fstream>

namespace fs = std::filesystem;

LogService::LogService(fs::path logDir) : m_dir(std::move(logDir))
{
    std::error_code ec;
    fs::create_directories(m_dir, ec);
}

fs::path LogService::todaysFile() const
{
    return m_dir / (util::nowString("%Y-%m-%d") + ".log");
}

void LogService::write(const std::string& account,
                       Role role,
                       const std::string& action,
                       const std::string& object,
                       const std::string& result,
                       const std::string& detail)
{
    const std::string line = util::nowString() + "|" + account + "|" + roleName(role) + "|" + action + "|" +
                             object + "|" + result + "|" + detail;

    std::ofstream out(todaysFile(), std::ios::binary | std::ios::app);
    if (!out) return;  // 日志失败不打断业务
    out << line << "\n";
}

std::vector<std::string> LogService::readAllLines() const
{
    std::vector<std::string> lines;
    std::error_code ec;
    if (!fs::exists(m_dir, ec)) return lines;

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(m_dir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".log") {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());

    for (const auto& file : files) {
        std::ifstream in(file, std::ios::binary);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) lines.push_back(line);
        }
    }
    return lines;
}

std::vector<std::string> LogService::recent(int maxLines) const
{
    auto lines = readAllLines();
    if ((int)lines.size() > maxLines) {
        lines.erase(lines.begin(), lines.end() - maxLines);
    }
    return lines;
}

std::vector<std::string> LogService::search(const std::string& keyword, int maxLines) const
{
    std::vector<std::string> result;
    for (const auto& line : readAllLines()) {
        if (util::containsIgnoreCase(line, keyword)) result.push_back(line);
    }
    if ((int)result.size() > maxLines) {
        result.erase(result.begin(), result.end() - maxLines);
    }
    return result;
}

std::vector<std::string> LogService::forAccount(const std::string& account, int maxLines) const
{
    std::vector<std::string> result;
    const std::string prefix = "|" + account + "|";
    for (const auto& line : readAllLines()) {
        if (line.find(prefix) != std::string::npos) result.push_back(line);
    }
    if ((int)result.size() > maxLines) {
        result.erase(result.begin(), result.end() - maxLines);
    }
    return result;
}

void LogService::clear()
{
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(m_dir, ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".log") {
            fs::remove(entry.path(), ec);
        }
    }
}
