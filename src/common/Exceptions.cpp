#include "common/Exceptions.h"

#include "common/StringUtil.h"

InvalidScoreException::InvalidScoreException(const std::string& studentNo, double value)
    : AppException("成绩 " + util::formatDouble(value) + " 超出 0 至 100 的合法范围（学号 " + studentNo + "），已拒绝保存"),
      m_value(value)
{
}

PermissionDeniedException::PermissionDeniedException(const std::string& account, const std::string& action)
    : AppException("账号 " + account + " 无权执行该操作：" + action)
{
}

DataFileException::DataFileException(const std::string& path, const std::string& reason)
    : AppException("数据文件读写失败：" + path + "（" + reason + "）")
{
}

NotFoundException::NotFoundException(const std::string& what)
    : AppException("未找到：" + what)
{
}

AuthException::AuthException(const std::string& message)
    : AppException(message)
{
}
