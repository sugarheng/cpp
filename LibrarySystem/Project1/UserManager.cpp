// UserManager.cpp - 账号管理实现，含账号文件的读写。
// 组合 Account；读写 accounts.dat 时借用 Storage。

#include "UserManager.h"

#include "Storage.h"
#include "TextUtil.h"

#include <iostream>

namespace {
    const char* kAccountFile = "accounts.dat";

    // 表头注释：Storage::readLines 会自动跳过 '#' 开头的行，
    // 所以这些字对程序无影响，只对人有用。
    const char* kAccountHeader = "# LibrarySystem accounts v1  (username|passwordHash|ROLE|readerId)";
}

UserManager::UserManager() {
}

// 读写：accounts.dat，坏行跳过。

// 读 accounts.dat，坏行跳过。
bool UserManager::load(const Storage& storage) {
    m_accounts.clear();

    std::vector<std::string> lines;
    if (!storage.readLines(kAccountFile, lines)) {
        return false;  // 首次运行：没有账号文件，交给 seedDefaults()
    }

    for (const std::string& line : lines) {
        Account account;
    // 某一行坏了就跳过，不让整个文件读不进来。
        if (Account::parse(line, account)) {
            m_accounts.push_back(account);
        }
    }

    // 文件被清空也要补默认管理员，
    // 否则谁都登不进来。
    if (m_accounts.empty()) {
        seedDefaults();
    }
    return true;
}

// 写回 accounts.dat。
bool UserManager::save(const Storage& storage) const {
    std::vector<std::string> lines;
    lines.push_back(kAccountHeader);
    for (const Account& a : m_accounts) {
        lines.push_back(a.serialize());
    }
    return storage.writeLines(kAccountFile, lines);
}

// 没账号时建 admin/admin123。
void UserManager::seedDefaults() {
    m_accounts.clear();
    m_accounts.push_back(Account("admin", "admin123", Role::ADMIN));
}

// 认证与账号：登录、开通、改密、删除。

// 用户名+密码换一个账号副本。
bool UserManager::authenticate(const std::string& username,
                               const std::string& plainPassword,
                               Account& out) const {
    for (const Account& a : m_accounts) {
        if (a.getUsername() == username) {
            if (a.checkPassword(plainPassword)) {
                out = a;  // 拷贝一份带出去
                return true;
            }
            return false;  // 用户名对了、密码错了 —— 直接失败，
                                          // 用户名唯一，不用再找。
        }
    }
    return false;
}

// 3~16 位字母数字下划线。
bool UserManager::isValidUsername(const std::string& username) {
    if (username.size() < 3 || username.size() > 16) return false;
    for (char c : username) {
        const bool ok = (c >= 'a' && c <= 'z') ||
                        (c >= 'A' && c <= 'Z') ||
                        (c >= '0' && c <= '9') ||
                        (c == '_');
        if (!ok) return false;
    }
    return true;
}

// 检查重名、绑定关系与密码规则。
bool UserManager::addAccount(const std::string& username,
                             const std::string& plainPassword,
                             Role               role,
                             const std::string& readerId,
                             std::string*       errorMsg) {
    // 失败原因写清楚，界面直接显示。
    if (!isValidUsername(username)) {
        if (errorMsg) *errorMsg = "用户名需为 3~16 位字母、数字或下划线。";
        return false;
    }
    for (const Account& a : m_accounts) {
        if (a.getUsername() == username) {
            if (errorMsg) *errorMsg = "用户名已被占用。";
            return false;
        }
    }
    if (role != Role::ADMIN) {
        if (readerId.empty()) {
            if (errorMsg) *errorMsg = "读者账号必须绑定一个读者编号。";
            return false;
        }
        if (hasAccountForReader(readerId)) {
            if (errorMsg) *errorMsg = "该读者已经绑定过账号了。";
            return false;
        }
    }

    // 先完整构造再校验，
    // 避免把非法密码的账号塞进容器。
    Account fresh(username, plainPassword, role, readerId);
    if (!fresh.setPassword(plainPassword)) {
        if (errorMsg) *errorMsg = "密码需为 6~20 位，且不能包含 '|'。";
        return false;
    }
    m_accounts.push_back(fresh);
    return true;
}

// 内置 admin 不能删。
bool UserManager::removeAccount(const std::string& username) {
    if (username == "admin") return false;

    for (std::size_t i = 0; i < m_accounts.size(); ++i) {
        if (m_accounts[i].getUsername() == username) {
    // erase 后元素自动前移。
            m_accounts.erase(m_accounts.begin() + static_cast<std::ptrdiff_t>(i));
            return true;
        }
    }
    return false;
}

// 旧密码不对直接失败。
bool UserManager::changePassword(const std::string& username,
                                 const std::string& oldPlain,
                                 const std::string& newPlain) {
    for (Account& a : m_accounts) {
        if (a.getUsername() == username) {
            if (!a.checkPassword(oldPlain)) return false;  // 旧密码不对
            return a.setPassword(newPlain);
        }
    }
    return false;
}

// 不校验旧密码，但新密码仍要合规。
bool UserManager::resetPassword(const std::string& username, const std::string& newPlain) {
    for (Account& a : m_accounts) {
        if (a.getUsername() == username) {
            return a.setPassword(newPlain);
        }
    }
    return false;
}

// 按用户名找，找不到返回 nullptr。
const Account* UserManager::find(const std::string& username) const {
    for (const Account& a : m_accounts) {
        if (a.getUsername() == username) return &a;
    }
    return nullptr;
}

// 一个读者只能绑一个账号，开通前先查。
bool UserManager::hasAccountForReader(const std::string& readerId) const {
    if (readerId.empty()) return false;
    for (const Account& a : m_accounts) {
        if (a.getReaderId() == readerId) return true;
    }
    return false;
}

// 列账号、角色和绑定的读者，不打印散列值。
void UserManager::printAll() const {
    std::cout << "  " << text::padTo("用户名", 18)
              << text::padTo("角色", 10)
              << text::padTo("关联读者", 14) << "密码\n";
    std::cout << "  " << std::string(58, '-') << "\n";
    for (const Account& a : m_accounts) {
        std::cout << "  " << text::padTo(a.getUsername(), 18)
                  << text::padTo(a.getRoleText(), 10)
                  << text::padTo(a.getReaderId().empty() ? "—" : a.getReaderId(), 14)
                  << "已加密\n";
    }
}
