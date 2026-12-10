// Account.cpp - 账号实现：角色转换、密码散列与序列化。
// 由 UserManager 管理，通过 readerId 关联 Reader。

#include "Account.h"

#include "TextUtil.h"

#include <cstdio>
#include <vector>

// 角色与文本的互相转换。
std::string roleToText(Role role) {
    switch (role) {
        case Role::ADMIN:   return "管理员";
        case Role::STUDENT: return "学生";
        case Role::TEACHER: return "教师";
    }
    return "未知";
}

std::string roleToTag(Role role) {
    switch (role) {
        case Role::ADMIN:   return "ADMIN";
        case Role::STUDENT: return "STUDENT";
        case Role::TEACHER: return "TEACHER";
    }
    return "UNKNOWN";
}

bool roleFromTag(const std::string& tag, Role& out) {
    if (tag == "ADMIN")   { out = Role::ADMIN;   return true; }
    if (tag == "STUDENT") { out = Role::STUDENT; return true; }
    if (tag == "TEACHER") { out = Role::TEACHER; return true; }
    return false;  // 认不出来就失败，绝不猜
}

Account::Account()
    : m_username("")
    , m_passwordHash("")
    , m_role(Role::STUDENT)
    , m_readerId("")
{
}

Account::Account(const std::string& username,
                 const std::string& plainPassword,
                 Role               role,
                 const std::string& readerId)
    : m_username(text::cleanField(username))
    , m_passwordHash(hash(plainPassword))
    , m_role(role)
    , m_readerId(text::cleanField(readerId))
{
}

// 密码：散列、校验、改密。

// 重新散列后比对。
bool Account::checkPassword(const std::string& plain) const {
    return !m_passwordHash.empty() && hash(plain) == m_passwordHash;
}

// 先校验，通过才改；失败保留原密码。
bool Account::setPassword(const std::string& plain) {
    if (plain.size() < 6 || plain.size() > 20) return false;
    if (plain.find('|') != std::string::npos)  return false;
    m_passwordHash = hash(plain);  // 只在全部校验通过后才改（失败原子性）
    return true;
}

// FNV-1a + 固定盐。
std::string Account::hash(const std::string& plain) {
    const std::string salt = "LibrarySystem@2026";
    unsigned long long h = 1469598103934665603ULL;  // FNV offset basis

    for (char c : salt) {
        h ^= static_cast<unsigned char>(c);
        h *= 1099511628211ULL;  // FNV prime
    }
    for (char c : plain) {
        h ^= static_cast<unsigned char>(c);
        h *= 1099511628211ULL;
    }

    char buf[24];
    std::snprintf(buf, sizeof(buf), "%016llx", h);
    return std::string(buf);
}

// 序列化：四段一行，读回时按顺序拆。

// 四段固定顺序。
std::string Account::serialize() const {
    return m_username + "|" + m_passwordHash + "|" + roleToTag(m_role) + "|" + m_readerId;
}

// 直接填私有成员，避免构造再散列一次。
bool Account::parse(const std::string& line, Account& out) {
    std::vector<std::string> f = text::split(line, '|');
    if (f.size() < 4) return false;

    Role role;
    if (!roleFromTag(f[2], role)) return false;
    if (f[0].empty()) return false;

    out.m_username     = f[0];
    out.m_passwordHash = f[1];
    out.m_role         = role;
    out.m_readerId     = f[3];
    return true;
}
