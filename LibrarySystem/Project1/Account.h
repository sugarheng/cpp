#pragma once

#include <string>

// 账号角色。用枚举而不是字符串，写错会在编译期报错。
enum class Role {
    ADMIN,    // 管理员
    STUDENT,  // 学生读者
    TEACHER   // 教师读者
};

std::string roleToText(Role role);   // 界面显示用的中文
std::string roleToTag(Role role);    // 存盘用的英文标签
bool        roleFromTag(const std::string& tag, Role& out);  // 把标签转成角色

// 登录账号。
//
// 账号与读者是关联而非继承：账号只保存 readerId，
// 需要姓名、院系时按这个编号去 Library 查，避免同一个人出现两份资料。
// 密码只保存散列，磁盘上不出现明文。
class Account {
public:
    // 默认构造，得到一个空账号。
    Account();
    // 按用户名、明文密码、角色、读者编号构造。
    Account(const std::string& username,
            const std::string& plainPassword,
            Role               role,
            const std::string& readerId = "");

    const std::string& getUsername() const { return m_username; }
    const std::string& getPasswordHash() const { return m_passwordHash; }
    const std::string& getReaderId() const { return m_readerId; }
    Role               getRole() const { return m_role; }
    std::string        getRoleText() const { return roleToText(m_role); }

    // 校验明文密码是否正确。
    bool checkPassword(const std::string& plain) const;

    // 设置新密码，只保存散列。
    bool setPassword(const std::string& plain);
    void setReaderId(const std::string& readerId) { m_readerId = readerId; }

    std::string serialize() const;  // 拼成一行存盘
    // 从一行文本解析出账号。
    static bool parse(const std::string& line, Account& out);

    // 计算 FNV-1a 64 位散列。
    static std::string hash(const std::string& plain);

private:
    std::string m_username;
    std::string m_passwordHash;
    Role        m_role;  // 密码散列，不存明文
    std::string m_readerId;      // 关联的读者编号，管理员为空
};
