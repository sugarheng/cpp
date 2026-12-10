// main.cpp - 程序入口：装配对象、载入数据、进入界面循环。
// 依赖 ConsoleUI、Library、UserManager；三个对象都建在栈上，退出时自动析构。

#include "Library.h"
#include "UserManager.h"
#include "Storage.h"
#include "ConsoleUI.h"

#include <iostream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

//解决乱码
static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

// 首次运行读者开通两个登录账号，一个学生，一个老师。
// （admin 由 UserManager::seedDefaults 负责）
static void seedDemoAccounts(UserManager& users, const Library& library) {
    if (users.find("student01") == nullptr &&
        library.findReaderById("2025001") != nullptr) {
        users.addAccount("student01", "123456", Role::STUDENT, "2025001");
    }
    if (users.find("teacher01") == nullptr &&
        library.findReaderById("T1001") != nullptr) {
        users.addAccount("teacher01", "123456", Role::TEACHER, "T1001");
    }
}

// 程序入口。
// 装配对象 → 载入数据（首次运行写示例数据）→ 进入界面循环 → 退出保存。
// Storage、Library、UserManager 都是 main 栈上的普通对象，
// 不 new 也不 delete，离开作用域自动销毁；ConsoleUI 只持有它们的引用。
// 析构顺序与构造顺序相反（ui → users → library → storage），
// 界面对象销毁时业务对象仍然有效，不会访问已释放的内存。
int main() {
    setupConsole();

    // 基础设施
    Storage     storage("data");  // 数据目录（相对可执行文件的工作目录）
    Library     library;  // 馆藏 + 读者 + 借还业务
    UserManager users;  // 账号与权限

    std::cout << "============================================================\n"
              << "        图书馆借阅管理系统  LibrarySystem v1.0\n"
              << "        面向对象程序设计（C++）· 项目答辩\n"
              << "============================================================\n\n";

    // 载入数据
    // 判断"首次运行"
    // 看数据目录里有没有 resources.dat。
    // 必须在 loadAll 之前判断，因为载入本身不会创建文件。
    const bool firstRun = !storage.exists("resources.dat");

    library.loadAll(storage);

    if (firstRun) {
        std::cout << "首次运行：正在生成演示数据（10 种馆藏 / 5 位读者）...\n";
        seedDemoData(library);
        library.saveAll(storage);
        std::cout << "演示数据已写入 " << storage.getDir() << " 目录。\n\n";
    }

    if (!users.load(storage)) {
        users.seedDefaults();  // 没有账号文件 → 建默认管理员
        users.save(storage);
    }
    seedDemoAccounts(users, library);  // 幂等：已存在就跳过

    std::cout << "数据载入完成：馆藏 " << library.getResourceCount()
              << " 种，读者 " << library.getReaderCount()
              << " 人，系统日期 " << library.getToday().toString() << "\n"
              << "（账户：admin/admin123    student01/123456    teacher01/123456）\n";

    // 进入界面循环。ConsoleUI 只持有引用，三个对象的生命周期由 main 决定。
    ConsoleUI ui(library, users, storage);
    const int code = ui.run();

    // 收尾：library 析构时会释放全部 new 出来的对象，
    // 依赖 BookBase 与 Reader 的虚析构函数。
    return code;
}
