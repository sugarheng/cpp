#pragma once

#include <string>
#include <vector>

#include "Account.h"
#include "Date.h"
#include "Library.h"
#include "UserManager.h"

class Storage;
class BookBase;

// 控制台界面。
// 分层中的最上层，做三件事：
//   1. 把馆藏、读者、统计结果展示给人看；
//   2. 把用户输入的文字转换成参数，并做格式校验；
//   3. 调用 Library 与 UserManager 完成实际操作。
// 界面层不判断“额度够不够”“光盘能不能借”，这些规则归 Reader 和 BookBase。
// 与三个业务对象是依赖关系：持有引用但不拥有，生命周期由 main 管理。
class ConsoleUI {
public:
    ConsoleUI(Library& library, UserManager& users, const Storage& storage);  // 构造界面，绑定三个业务对象

    // 主循环：登录 → 按角色进入菜单 → 注销 → 再次登录，直到选择退出。
    // 返回 0 表示正常结束；退出前会把数据写回文件。
    int run();  // 主循环，返回进程退出码

private:
    // 登录与注销。登录最多尝试三次，成功后把账号存入 m_current。
    bool login();  // 登录，可尝试三次
    void logout();  // 注销当前账号

    // 两套主菜单：管理员与读者看到的功能不同
    void adminMenu();
    void readerMenu();

    // 管理员子菜单
    void resourceMenu();
    void readerAdminMenu();
    void accountMenu();
    void queryMenu();
    void recordMenu();

    // 馆藏操作
    void doAddResource();
    void doRemoveResource();
    void doModifyResource();
    void doChangeCount(bool increase);  // 增加或减少复本
    void doShowOneResource();

    // 读者操作
    void doAddReader();
    void doModifyReader();
    void doRemoveReader();

    // 借还操作。读者登录时自动使用自己的编号，管理员需要手动输入。
    void doBorrow();
    void doReturn();
    void doRenew();

    // 查询与报表
    void doBrowse();
    void doSearch();
    void doStatistics();
    void doOverdueReport();
    void doAllRecords();
    void doMyRecords();

    // 账号操作
    void doAddAccount();
    void doRemoveAccount();
    void doResetPassword();
    void doChangeMyPassword();

    // 读者自助与系统设置
    void doPayFine();
    void doShowMyInfo();
    void doSetDate();   // 调整系统日期，用于演示逾期
    void doSave();

    // 输入辅助。全部使用 getline，避免 >> 与 getline 混用时读到空串。
    std::string readLine(const std::string& prompt);  // 读一行文本
    int         readInt(const std::string& prompt, int lo, int hi);  // 读整数并检查范围
    int         readIntAllowEmpty(const std::string& prompt, int defaultValue);  // 读整数，回车取默认值
    double      readDouble(const std::string& prompt, double lo, double hi);  // 读浮点数并检查范围
    bool        readDate(const std::string& prompt, Date& out);  // 返回 false 表示取消
    bool        confirm(const std::string& prompt);  // 询问 y/n

    // 输出辅助
    void header(const std::string& title) const;  // 打印带标题的分隔框
    void pause() const;  // 非交互环境自动跳过
    void showResourceTable(const std::vector<const BookBase*>& list) const;  // 按表格输出资源列表
    void showCurrentUser() const;  // 显示当前登录者

    bool isAdmin() const { return m_current.getRole() == Role::ADMIN; }
    bool isReader() const { return !isAdmin(); }

private:
    // 依赖关系。界面层只持有引用，不拥有业务对象，
    // 三个对象的生命周期由 main 管理。
    Library&       m_lib;
    UserManager&   m_users;
    const Storage& m_storage;
    Account        m_current;  // 当前登录账号
    bool           m_eof;      // 输入结束，用于非交互场景安全退出
    bool           m_quit;     // 用户选择退出程序
};
