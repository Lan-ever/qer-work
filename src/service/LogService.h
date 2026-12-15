#pragma once

#include "model/User.h"

#include <filesystem>
#include <string>
#include <vector>

// 操作日志：按天切分，写文件失败不影响主流程。
class LogService
{
public:
    explicit LogService(std::filesystem::path logDir);

    void write(const std::string& account,
               Role role,
               const std::string& action,
               const std::string& object,
               const std::string& result,
               const std::string& detail);

    std::vector<std::string> recent(int maxLines = 30) const;
    std::vector<std::string> search(const std::string& keyword, int maxLines = 50) const;
    std::vector<std::string> forAccount(const std::string& account, int maxLines = 20) const;
    void clear();

private:
    std::vector<std::string> readAllLines() const;
    std::filesystem::path todaysFile() const;

    std::filesystem::path m_dir;
};
