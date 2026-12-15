#include "common/Crypto.h"

#include "common/Exceptions.h"

#include <windows.h>
#include <bcrypt.h>

#include <iomanip>
#include <random>
#include <sstream>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

namespace util {

namespace {

std::string toHex(const unsigned char* data, size_t size)
{
    static const char digits[] = "0123456789abcdef";
    std::string out;
    out.reserve(size * 2);
    for (size_t i = 0; i < size; ++i) {
        out.push_back(digits[data[i] >> 4]);
        out.push_back(digits[data[i] & 0x0F]);
    }
    return out;
}

}  // namespace

std::string sha256Hex(const std::string& data)
{
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    if (!BCRYPT_SUCCESS(status)) {
        throw AppException("无法初始化 SHA-256 算法");
    }

    DWORD objectSize = 0;
    DWORD resultSize = 0;
    BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objectSize, sizeof(objectSize), &resultSize, 0);
    std::vector<unsigned char> object(objectSize);

    status = BCryptCreateHash(alg, &hash, object.data(), objectSize, nullptr, 0, 0);
    if (!BCRYPT_SUCCESS(status)) {
        BCryptCloseAlgorithmProvider(alg, 0);
        throw AppException("无法创建 SHA-256 上下文");
    }

    const unsigned char empty = 0;
    const unsigned char* bytes = data.empty() ? &empty : (const unsigned char*)data.data();
    status = BCryptHashData(hash, (PUCHAR)bytes, (ULONG)data.size(), 0);

    unsigned char digest[32] = {0};
    if (BCRYPT_SUCCESS(status)) {
        status = BCryptFinishHash(hash, digest, sizeof(digest), 0);
    }

    BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);

    if (!BCRYPT_SUCCESS(status)) {
        throw AppException("SHA-256 计算失败");
    }
    return toHex(digest, sizeof(digest));
}

std::string randomHex(size_t bytes)
{
    std::random_device rd;
    std::mt19937_64 gen(((uint64_t)rd() << 32) ^ rd());
    std::uniform_int_distribution<int> dist(0, 255);

    std::vector<unsigned char> buffer(bytes);
    for (auto& b : buffer) b = (unsigned char)dist(gen);
    return toHex(buffer.data(), buffer.size());
}

std::string hashPassword(const std::string& salt, const std::string& password)
{
    return sha256Hex(salt + password);
}

}  // namespace util
