#pragma once

#include <string>

namespace util {

// SHA-256（调用 Windows BCrypt，避免自己实现密码学算法）
std::string sha256Hex(const std::string& data);

// 随机盐，返回十六进制字符串
std::string randomHex(size_t bytes);

// 口令摘要 = SHA256(salt + password)
std::string hashPassword(const std::string& salt, const std::string& password);

}  // namespace util
