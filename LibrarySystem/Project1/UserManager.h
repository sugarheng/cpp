#pragma once

#include <string>
#include <vector>

#include "Account.h"

class Storage;

// 账号管理。
//
// 单独成一个类，是因为“谁能登录”与“馆藏怎么借”是两件不同的事：
// 数据不同（accounts.dat 与 resources.dat 分离），规则也不同。
// 与 Storage 是依赖关系，只在读写账号文件时借用。
class UserManager {
public:
    UserManager();

    // 从 accounts.dat 读取账号。
    bool load(const Storage& storage);
    bool save(const Storage& storage) const;  // 写 accounts.dat

    void seedDefaults();  // 生成默认管理员

    // 认证成功时把账号拷贝到 out。
    // 不返回指针，避免调用方长期持有后因账号被删而悬空。
    bool authenticate(const std::string& username,
                      const std::string& plainPassword,
                      Account& out) const;

    // 开通账号。errorMsg 带回失败原因，供界面直接显示。
    bool addAccount(const std::string& username,
                    const std::string& plainPassword,
                    Role               role,
                    const std::string& readerId = "",
                    std::string*       errorMsg = nullptr);

    bool removeAccount(const std::string& username);  // 删除账号，admin 不能删

    // 用户自行修改，需要验证旧密码
    bool changePassword(const std::string& username,
                        const std::string& oldPlain,
                        const std::string& newPlain);

    // 管理员重置他人密码。
    bool resetPassword(const std::string& username, const std::string& newPlain);

    const Account* find(const std::string& username) const;  // 按用户名查找，找不到返回 nullptr
    const std::vector<Account>& accounts() const { return m_accounts; }  // 拿到账号表，只能看不能改

    bool hasAccountForReader(const std::string& readerId) const;  // 判断读者是否已绑账号

    void printAll() const;  // 列出全部账号

private:
    static bool isValidUsername(const std::string& username);

    std::vector<Account> m_accounts;
};
