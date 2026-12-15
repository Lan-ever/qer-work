#include "service/BackupService.h"

#include "common/Exceptions.h"
#include "common/StringUtil.h"

#include <algorithm>
#include <fstream>
#include <functional>

namespace fs = std::filesystem;

BackupService::BackupService(DataStore& store) : m_store(store)
{
}

std::string BackupService::createBackup()
{
    const std::string name = util::nowString("%Y%m%d_%H%M%S");
    const fs::path target = m_store.backupDir() / name;

    std::error_code ec;
    fs::create_directories(target, ec);
    if (ec) throw DataFileException(target.string(), "无法创建备份目录");

    int files = 0;
    for (const auto& entry : fs::directory_iterator(m_store.dataDir(), ec)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".csv") continue;
        fs::copy_file(entry.path(), target / entry.path().filename(),
                      fs::copy_options::overwrite_existing, ec);
        if (ec) throw DataFileException(entry.path().string(), "备份复制失败：" + ec.message());
        ++files;
    }

    {
        std::ofstream manifest(target / "manifest.txt", std::ios::binary);
        manifest << "备份时间：" << util::nowString() << "\n";
        manifest << "文件数：" << files << "\n";
        manifest << "学生数：" << m_store.students().size() << "\n";
        manifest << "成绩条数：" << m_store.scores().size() << "\n";
    }

    return name;
}

std::vector<std::string> BackupService::listBackups() const
{
    std::vector<std::string> names;
    std::error_code ec;
    if (!fs::exists(m_store.backupDir(), ec)) return names;

    for (const auto& entry : fs::directory_iterator(m_store.backupDir(), ec)) {
        if (entry.is_directory()) names.push_back(entry.path().filename().string());
    }
    std::sort(names.begin(), names.end(), std::greater<std::string>());
    return names;
}

void BackupService::restore(const std::string& backupName)
{
    const fs::path source = m_store.backupDir() / backupName;
    std::error_code ec;
    if (!fs::exists(source, ec)) throw NotFoundException("备份 " + backupName);

    int files = 0;
    for (const auto& entry : fs::directory_iterator(source, ec)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".csv") continue;
        fs::copy_file(entry.path(), m_store.dataDir() / entry.path().filename(),
                      fs::copy_options::overwrite_existing, ec);
        if (ec) throw DataFileException(entry.path().string(), "恢复失败：" + ec.message());
        ++files;
    }

    if (files == 0) throw DataFileException(source.string(), "备份中没有数据文件");
    m_store.reload();
}

