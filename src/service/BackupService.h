#pragma once

#include "repository/DataStore.h"

#include <string>
#include <vector>

// 备份与恢复：把 data 目录整体复制到 backup/<时间戳>/，恢复时再复制回去。
class BackupService
{
public:
    explicit BackupService(DataStore& store);

    std::string createBackup();
    std::vector<std::string> listBackups() const;
    void restore(const std::string& backupName);

private:
    DataStore& m_store;
};
