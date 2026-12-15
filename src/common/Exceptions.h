#pragma once

#include <stdexcept>
#include <string>

// 统一的业务异常体系：界面层只捕获 AppException，就能得到可读的中文提示。
class AppException : public std::runtime_error
{
public:
    explicit AppException(const std::string& message) : std::runtime_error(message) {}
};

class InvalidScoreException : public AppException
{
public:
    InvalidScoreException(const std::string& studentNo, double value);
    double value() const { return m_value; }

private:
    double m_value;
};

class PermissionDeniedException : public AppException
{
public:
    PermissionDeniedException(const std::string& account, const std::string& action);
};

class DataFileException : public AppException
{
public:
    DataFileException(const std::string& path, const std::string& reason);
};

class NotFoundException : public AppException
{
public:
    explicit NotFoundException(const std::string& what);
};

class AuthException : public AppException
{
public:
    explicit AuthException(const std::string& message);
};
