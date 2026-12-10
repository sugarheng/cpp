// ConsoleUI.cpp - 界面实现：展示数据、接收输入、调用业务接口。
// 调用 Library 和 UserManager；只持引用，不拥有业务对象。

#include "ConsoleUI.h"

#include "Storage.h"
#include "TextUtil.h"

#include "Book.h"
#include "Magazine.h"
#include "EResource.h"
#include "VideoDisc.h"
#include "Student.h"
#include "Teacher.h"

#include <cstdio>
#include <iostream>
#include <iomanip>
#include <vector>

// 交互式终端判断：重定向输入时（自动化测试）不要停在那里等回车
#ifdef _WIN32
#include <io.h>
#define LIB_ISATTY() (_isatty(_fileno(stdin)) != 0)
#else
#include <unistd.h>
#define LIB_ISATTY() (isatty(fileno(stdin)) != 0)
#endif

namespace {
    const char* kLine = "------------------------------------------------------------";
}

ConsoleUI::ConsoleUI(Library& library, UserManager& users, const Storage& storage)
    : m_lib(library)
    , m_users(users)
    , m_storage(storage)
    , m_current()
    , m_eof(false)
    , m_quit(false)
{
}

// 主循环与登录：登录、分发菜单、注销。

// 主循环：登录 → 菜单 → 注销，直到选退出。
int ConsoleUI::run() {
    while (!m_eof && !m_quit) {
        if (!login()) {
            continue;  // 登录失败/取消，回到登录界面
        }

        if (isAdmin()) {
            adminMenu();
        } else {
            readerMenu();
        }
        logout();
    }

    // 退出前保存
    const bool okLib   = m_lib.saveAll(m_storage);
    const bool okUsers = m_users.save(m_storage);

    std::cout << "\n" << kLine << "\n";
    if (okLib && okUsers) {
        std::cout << "  数据已保存到 " << m_storage.getDir() << " 目录。\n";
    } else {
        std::cout << "  [警告] 数据保存失败，请检查目录权限。\n";
    }
    std::cout << "  感谢使用，再见。\n" << kLine << "\n";
    return 0;
}

// 最多试三次，成功就把账号存进 m_current。
bool ConsoleUI::login() {
    if (m_eof) return false;

    std::cout << "\n"
              << "============================================================\n"
              << "                        用 户 登 录\n"
              << "============================================================\n"
              << "  系统日期：" << m_lib.getToday().toString()
              << "      馆藏 " << m_lib.getResourceCount()
              << " 种 / 读者 " << m_lib.getReaderCount() << " 人\n"
              << "  默认管理员账号：admin    密码：admin123\n"
              << kLine << "\n";

    for (int attempt = 1; attempt <= 3 && !m_eof; ++attempt) {
        const std::string username = readLine("  用户名（输入 0 退出程序）：");
        if (m_eof) return false;
        if (username == "0") {
            m_quit = true;
            return false;
        }

        const std::string password = readLine("  密码  ：");
        if (m_eof) return false;

        Account account;
        if (m_users.authenticate(username, password, account)) {
            m_current = account;
            std::cout << "\n  [登录成功] 欢迎，" << username
                      << "（" << account.getRoleText() << "）\n";
            return true;
        }

        std::cout << "  [登录失败] 用户名或密码错误（第 " << attempt << "/3 次）\n\n";
    }

    if (!m_eof) {
        std::cout << "  连续 3 次登录失败，程序退出。\n";
        m_quit = true;
    }
    return false;
}

// 清空账号，回登录页。
void ConsoleUI::logout() {
    // 每次离开角色菜单都存一次盘：万一接下来直接关窗口，数据也不会丢。
    m_lib.saveAll(m_storage);
    m_users.save(m_storage);
    m_current = Account();
    std::cout << "\n  [已注销] 数据已保存。\n";
}

// 菜单：管理员和读者两套，按角色进入。

// 管理员菜单。
void ConsoleUI::adminMenu() {
    while (!m_eof && !m_quit) {
        header("管理员工作台");
        showCurrentUser();

        std::cout << "   1. 馆藏管理       （新增 / 删除 / 修改 / 数量调整 / 详情）\n"
                  << "   2. 读者管理       （登记 / 修改 / 注销 / 查看）\n"
                  << "   3. 借还业务       （借出 / 归还 / 续借）\n"
                  << "   4. 查询与统计     （搜索 / 分类统计 / 全馆一览）\n"
                  << "   5. 记录与报表     （借阅记录 / 逾期清单）\n"
                  << "   6. 账号管理       （开通 / 删除 / 重置密码）\n"
                  << "   7. 系统设置       （修改系统日期）\n"
                  << "   8. 立即保存数据\n"
                  << "   0. 注销（返回登录）\n"
                  << kLine << "\n";

        switch (readInt("  请选择：", 0, 8)) {
            case 0: return;
            case 1: resourceMenu();    break;
            case 2: readerAdminMenu(); break;
            case 3:
                std::cout << "\n  1. 借出   2. 归还   3. 续借   0. 返回\n";
                switch (readInt("  请选择：", 0, 3)) {
                    case 1: doBorrow(); break;
                    case 2: doReturn(); break;
                    case 3: doRenew();  break;
                    default: break;
                }
                break;
            case 4: queryMenu();  break;
            case 5: recordMenu(); break;
            case 6: accountMenu(); break;
            case 7: doSetDate();  break;
            case 8: doSave();     break;
            default: break;
        }
    }
}

// 读者菜单，借还时自动带上自己的编号。
void ConsoleUI::readerMenu() {
    while (!m_eof && !m_quit) {
        Reader* me = m_lib.findReaderById(m_current.getReaderId());
        if (me == nullptr) {
            std::cout << "  [错误] 账号 " << m_current.getUsername()
                      << " 关联的读者档案不存在，请联系管理员。\n";
            return;
        }

        header("读者工作台");
        showCurrentUser();

        std::cout << "   1. 浏览馆藏       （全部 / 按类型）\n"
                  << "   2. 搜索资源\n"
                  << "   3. 借阅资源\n"
                  << "   4. 归还资源\n"
                  << "   5. 续借资源\n"
                  << "   6. 我的借阅记录\n"
                  << "   7. 我的信息\n"
                  << "   8. 缴纳罚款\n"
                  << "   9. 修改密码\n"
                  << "   0. 注销（返回登录）\n"
                  << kLine << "\n";

        switch (readInt("  请选择：", 0, 9)) {
            case 0: return;
            case 1: doBrowse();        break;
            case 2: doSearch();        break;
            case 3: doBorrow();        break;
            case 4: doReturn();        break;
            case 5: doRenew();         break;
            case 6: doMyRecords();     break;
            case 7: doShowMyInfo();    break;
            case 8: doPayFine();       break;
            case 9: doChangeMyPassword(); break;
            default: break;
        }
    }
}

// 馆藏管理入口。
void ConsoleUI::resourceMenu() {
    while (!m_eof && !m_quit) {
        header("馆藏管理");

        std::cout << "   1. 新增资源\n"
                  << "   2. 删除资源\n"
                  << "   3. 修改资源信息\n"
                  << "   4. 增加数量（采购 / 补货）\n"
                  << "   5. 减少数量（破损 / 剔除）\n"
                  << "   6. 查看某资源详情\n"
                  << "   7. 全馆资源一览表\n"
                  << "   0. 返回\n"
                  << kLine << "\n";

        switch (readInt("  请选择：", 0, 7)) {
            case 0: return;
            case 1: doAddResource();      break;
            case 2: doRemoveResource();   break;
            case 3: doModifyResource();   break;
            case 4: doChangeCount(true);  break;
            case 5: doChangeCount(false); break;
            case 6: doShowOneResource();  break;
            case 7:
                m_lib.showResourceList();
                pause();
                break;
            default: break;
        }
    }
}

// 馆藏操作：增删改、调数量、看详情。

// 按类型收集字段，建好后交给 Library 接管。
void ConsoleUI::doAddResource() {
    header("新增资源");
    std::cout << "   1. 一般图书    2. 杂志    3. 电子资源    4. 音像光盘    0. 取消\n";
    const int type = readInt("  资源类型：", 0, 4);
    if (type == 0 || m_eof) return;

    const std::string title = readLine("  名称：");
    if (title.empty()) {
        std::cout << "  [取消] 名称不能为空。\n";
        return;
    }

    std::string id;
    switch (type) {
        case 1: id = readLine("  ISBN：");        break;
        case 2: id = readLine("  ISSN：");        break;
        case 3: id = readLine("  访问编号：");    break;
        case 4: id = readLine("  ISRC：");        break;
        default: return;
    }
    if (id.empty()) {
        std::cout << "  [取消] 编号不能为空。\n";
        return;
    }

    const std::string publisher = readLine(type == 3 ? "  提供方：" : "  出版 / 发行方：");

    BookBase* resource = nullptr;

    if (type == 1) {
        const std::string author = readLine("  作者：");
        const double price = readDouble("  价格（元）：", 0.0, 100000.0);
        const int    pages = readInt("  页数：", 0, 100000);
        const int    count = readInt("  馆藏数量：", 1, 999);
        resource = new Book(title, id, publisher, author, price, pages, count);

    } else if (type == 2) {
        const int    year  = readInt("  出版年份（0 表示暂不登记）：", 0, 2200);
        const int    issue = readInt("  期号：", 0, 999);
        const double price = readDouble("  单价（元）：", 0.0, 100000.0);
        const int    count = readInt("  馆藏数量：", 1, 999);
        resource = new Magazine(title, id, publisher, year, issue, price, count);

    } else if (type == 3) {
        const std::string format = readLine("  文件格式（如 PDF）：");
        const double sizeMB = readDouble("  文件大小（MB）：", 0.0, 1000000.0);
        const int    count  = readInt("  并发授权数：", 1, 999);
        const std::string url = readLine("  新访问地址：");
        resource = new EResource(title, id, publisher, format, sizeMB, count, url);

    } else {
        const std::string format = readLine("  载体格式（DVD / BD / CD）：");
        const int duration = readInt("  时长（分钟）：", 0, 10000);
        const std::string language = readLine("  语种：");
        const int count = readInt("  馆藏数量：", 1, 999);
        resource = new VideoDisc(title, id, publisher, format, duration, language, count);
    }

    if (resource == nullptr) return;

    // 编号格式不合规时先警告，让管理员确认 ， 而不是直接拒绝。
    // 现实中确实存在自编号、临时编号，一刀切拒绝反而不好用。
    if (!resource->isIdentifierValid()) {
        std::cout << "  [提示] 该编号不符合 " << resource->getIdentifierLabel()
                  << " 的格式规范。\n";
        if (!confirm("  仍然入库？(y/N)：")) {
            delete resource;
            std::cout << "  [取消] 未入库。\n";
            return;
        }
    }

    m_lib.addResource(resource);  // 失败时由 addResource 负责 delete
}

// 先确认存在、再二次确认；有未归还记录时必须拒绝，避免记录指向已删除的资源。
void ConsoleUI::doRemoveResource() {
    header("删除资源");
    const std::string id = readLine("  资源编号：");
    if (id.empty() || m_eof) return;

    const BookBase* res = m_lib.findById(id);
    if (res == nullptr) {
        std::cout << "  [失败] 未找到资源：" << id << "\n";
        return;
    }
    std::cout << "  将要删除：" << res->getTypeName() << "《" << res->getTitle() << "》\n";
    if (!confirm("  确认删除？(y/N)：")) {
        std::cout << "  [取消] 未删除。\n";
        return;
    }
    m_lib.removeResource(id);
}

// 改资源：公共字段直接改，特有字段按真实类型改。
void ConsoleUI::doModifyResource() {
    header("修改资源信息");
    const std::string id = readLine("  资源编号：");
    if (id.empty() || m_eof) return;

    BookBase* res = m_lib.findById(id);
    if (res == nullptr) {
        std::cout << "  [失败] 未找到资源：" << id << "\n";
        return;
    }

    res->printInfo();
    std::cout << "   1. 修改名称\n"
              << "   2. 修改出版 / 提供方\n"
              << "   3. 修改该类型特有字段\n"
              << "   0. 取消\n";

    switch (readInt("  请选择：", 0, 3)) {
        case 1: {
            const std::string title = readLine("  新名称：");
            std::cout << (res->setTitle(title) ? "  [成功] 名称已修改。\n"
                                              : "  [失败] 名称不能为空。\n");
            break;
        }
        case 2: {
            const std::string publisher = readLine("  新出版 / 提供方：");
            std::cout << (res->setPublisher(publisher) ? "  [成功] 出版方已修改。\n"
                                                       : "  [失败] 出版方不能为空。\n");
            break;
        }
        case 3: {
            // 改特有字段只能用 dynamic_cast：各类型的字段名和参数都不一样，
            // 没法统一成一个虚函数签名，代价是这里得认识四个具体类。
            if (Book* book = dynamic_cast<Book*>(res)) {
                const std::string author = readLine("  作者（当前 " + book->getAuthor() + "）：");
                const double price = readDouble("  新价格（当前 " + text::money(book->getPrice()) + "）：", 0.0, 100000.0);
                const int pages = readInt("  新页数（当前 " + std::to_string(book->getPages()) + "）：", 0, 100000);
                const bool ok = book->setAuthor(author) && book->setPrice(price) && book->setPages(pages);
                std::cout << (ok ? "  [成功] 图书信息已修改。\n"
                                 : "  [失败] 输入不合法（作者不能为空，价格/页数需合理）。\n");
            } else if (Magazine* mag = dynamic_cast<Magazine*>(res)) {
                const int year  = readInt("  新出版年份（当前 " + std::to_string(mag->getYear()) + "）：", 1900, 2200);
                const int issue = readInt("  新期号（当前 " + std::to_string(mag->getIssue()) + "）：", 0, 999);
                const double price = readDouble("  新单价：", 0.0, 100000.0);
                const bool ok = mag->setYear(year) && mag->setIssue(issue) && mag->setPrice(price);
                std::cout << (ok ? "  [成功] 杂志信息已修改。\n" : "  [失败] 输入不合法。\n");
            } else if (EResource* er = dynamic_cast<EResource*>(res)) {
                const std::string format = readLine("  新格式（当前 " + er->getFormat() + "）：");
                const double sizeMB = readDouble("  新大小 MB（当前 " + std::to_string(er->getSizeMB()) + "）：", 0.0, 1000000.0);
                const std::string url = readLine("  新访问地址：");
                const bool ok = er->setFormat(format) && er->setSizeMB(sizeMB) && er->setUrl(url);
                std::cout << (ok ? "  [成功] 电子资源信息已修改。\n" : "  [失败] 输入不合法。\n");
            } else if (VideoDisc* disc = dynamic_cast<VideoDisc*>(res)) {
                const std::string format = readLine("  新载体格式（当前 " + disc->getDiscFormat() + "）：");
                const int duration = readInt("  新时长（当前 " + std::to_string(disc->getDurationMin()) + " 分钟）：", 0, 10000);
                const std::string language = readLine("  新语种（当前 " + disc->getLanguage() + "）：");
                const bool ok = disc->setDiscFormat(format) && disc->setDurationMin(duration) &&
                                disc->setLanguage(language);
                std::cout << (ok ? "  [成功] 光盘信息已修改。\n" : "  [失败] 输入不合法。\n");
            }
            break;
        }
        default:
            break;
    }
}

// 加减复本共用一个流程，参数只管方向。
void ConsoleUI::doChangeCount(bool increase) {
    header(increase ? "增加馆藏数量" : "减少馆藏数量");
    const std::string id = readLine("  资源编号：");
    if (id.empty() || m_eof) return;

    const int n = readInt("  数量：", 1, 999);
    if (increase) {
        m_lib.addCopies(id, n);
    } else {
        m_lib.removeCopies(id, n);
    }
}

// 按编号找到后调用虚函数 printInfo，输出内容随真实类型而变。
void ConsoleUI::doShowOneResource() {
    header("资源详情");
    const std::string id = readLine("  资源编号（可留空查看全部）：");
    if (!id.empty()) {
        m_lib.showResource(id);
    } else {
        m_lib.showResourceList();
    }
    pause();
}

// 读者管理入口。
void ConsoleUI::readerAdminMenu() {
    while (!m_eof && !m_quit) {
        header("读者管理");

        std::cout << "   1. 登记新读者\n"
                  << "   2. 修改读者信息\n"
                  << "   3. 注销读者\n"
                  << "   4. 查看全部读者\n"
                  << "   5. 查看某读者详情\n"
                  << "   6. 查看某读者借阅记录\n"
                  << "   0. 返回\n"
                  << kLine << "\n";

        switch (readInt("  请选择：", 0, 6)) {
            case 0: return;
            case 1: doAddReader();    break;
            case 2: doModifyReader(); break;
            case 3: doRemoveReader(); break;
            case 4:
                m_lib.showAllReaders();
                pause();
                break;
            case 5: {
                const std::string id = readLine("  读者编号：");
                if (const Reader* r = m_lib.findReaderById(id)) {
                    r->print();
                    r->printRecords(m_lib.getToday());
                } else {
                    std::cout << "  [失败] 未找到读者：" << id << "\n";
                }
                pause();
                break;
            }
            case 6: {
                const std::string id = readLine("  读者编号：");
                m_lib.showReaderRecords(id);
                pause();
                break;
            }
            default: break;
        }
    }
}

// 读者操作：登记、修改、注销。

// 先选类型（学生/教师），再收集各自的字段；编号重复直接拒绝。
void ConsoleUI::doAddReader() {
    header("登记新读者");
    std::cout << "   1. 学生    2. 教师    0. 取消\n";
    const int type = readInt("  读者类型：", 0, 2);
    if (type == 0 || m_eof) return;

    const std::string id   = readLine(type == 1 ? "  学号：" : "  工号：");
    const std::string name = readLine("  姓名：");
    const std::string dept = readLine("  院系：");
    if (id.empty() || name.empty() || dept.empty()) {
        std::cout << "  [取消] 编号、姓名、院系都不能为空。\n";
        return;
    }

    Reader* reader = nullptr;
    if (type == 1) {
        const std::string grade = readLine("  年级（如 2025级）：");
        const int maxBorrow = readIntAllowEmpty("  最大借阅数量（回车默认 5）：", 5);
        reader = new Student(id, name, dept, grade, maxBorrow);
    } else {
        const std::string title = readLine("  职称（如 副教授）：");
        const int maxBorrow = readIntAllowEmpty("  最大借阅数量（回车默认 10）：", 10);
        reader = new Teacher(id, name, dept, title, maxBorrow);
    }

    if (!m_lib.addReader(reader)) return;  // 失败时 addReader 负责 delete

    // 顺手开通登录账号登记完读者后问一句，省得再去账号管理里点一遍。
    if (confirm("  是否为该读者开通登录账号？(y/N)：")) {
        const std::string username = readLine("  登录用户名（3~16 位字母/数字/下划线）：");
        const std::string password = readLine("  初始密码（6~20 位）：");

        std::string error;
        const Role role = (type == 1) ? Role::STUDENT : Role::TEACHER;
        if (m_users.addAccount(username, password, role, id, &error)) {
            std::cout << "  [成功] 账号 " << username << " 已开通。\n";
            m_users.save(m_storage);
        } else {
            std::cout << "  [失败] " << error << "\n";
        }
    }
}

// 公共字段直接改，年级和职称按真实类型改。
void ConsoleUI::doModifyReader() {
    header("修改读者信息");
    const std::string id = readLine("  读者编号：");
    if (id.empty() || m_eof) return;

    Reader* reader = m_lib.findReaderById(id);
    if (reader == nullptr) {
        std::cout << "  [失败] 未找到读者：" << id << "\n";
        return;
    }
    reader->print();

    std::cout << "   1. 修改姓名\n"
              << "   2. 修改院系\n"
              << "   3. 修改最大借阅数量\n"
              << "   4. 修改类型特有字段\n"
              << "   0. 取消\n";

    switch (readInt("  请选择：", 0, 4)) {
        case 1: {
            const std::string name = readLine("  新姓名：");
            std::cout << (reader->setName(name) ? "  [成功] 已修改。\n" : "  [失败] 姓名不能为空。\n");
            break;
        }
        case 2: {
            const std::string dept = readLine("  新院系：");
            std::cout << (reader->setDepartment(dept) ? "  [成功] 已修改。\n" : "  [失败] 院系不能为空。\n");
            break;
        }
        case 3: {
            const int maxBorrow = readInt("  新的最大借阅数量：", 1, 99);
            std::cout << (reader->setMaxBorrow(maxBorrow)
                              ? "  [成功] 已修改。\n"
                              : "  [失败] 新上限不能低于当前已借数量。\n");
            break;
        }
        case 4: {
            if (Student* student = dynamic_cast<Student*>(reader)) {
                const std::string grade = readLine("  新年级（当前 " + student->getGrade() + "）：");
                std::cout << (student->setGrade(grade) ? "  [成功] 已修改。\n" : "  [失败] 不能为空。\n");
            } else if (Teacher* teacher = dynamic_cast<Teacher*>(reader)) {
                const std::string title = readLine("  新职称（当前 " + teacher->getTitle() + "）：");
                std::cout << (teacher->setTitle(title) ? "  [成功] 已修改。\n" : "  [失败] 不能为空。\n");
            }
            break;
        }
        default: break;
    }
}

// 注销读者：有未还拒绝，删完顺手清账号。
void ConsoleUI::doRemoveReader() {
    header("注销读者");
    const std::string id = readLine("  读者编号：");
    if (id.empty() || m_eof) return;

    const Reader* reader = m_lib.findReaderById(id);
    if (reader == nullptr) {
        std::cout << "  [失败] 未找到读者：" << id << "\n";
        return;
    }
    std::cout << "  将要注销：" << reader->getReaderType() << " " << reader->getName()
              << "（" << reader->getId() << "）\n";
    if (!confirm("  确认注销？(y/N)：")) {
        std::cout << "  [取消] 未注销。\n";
        return;
    }

    // 先取用户名，再删账号
    // 不能在遍历 accounts() 的循环里调用 removeAccount() ，
    // erase 会让迭代器失效，那是一个典型的"边遍历边删除"错误。
    std::string boundAccount;
    for (const Account& a : m_users.accounts()) {
        if (a.getReaderId() == id) {
            boundAccount = a.getUsername();
            break;
        }
    }

    if (m_lib.removeReader(id)) {
        // 读者没了，绑定的账号也应一起清理，
        // 否则会留下"登录成功但找不到档案"的孤儿账号。
        if (!boundAccount.empty()) {
            m_users.removeAccount(boundAccount);
            std::cout << "  [提示] 关联账号 " << boundAccount << " 已一并删除。\n";
        }
    }
}

// 借还：借书、还书、续借。

// 读者登录时用本人编号，管理员手动输。
void ConsoleUI::doBorrow() {
    header("借阅资源");

    std::string readerId;
    if (isReader()) {
        readerId = m_current.getReaderId();
    } else {
        readerId = readLine("  读者编号：");
    }
    if (readerId.empty() || m_eof) return;

    std::cout << "\n  可借资源如下（只列还有余量的）：\n";
    std::vector<const BookBase*> available;
    for (const BookBase* r : m_lib.getResources()) {
        if (r->isAvailable()) available.push_back(r);
    }
    showResourceTable(available);

    const std::string resourceId = readLine("\n  资源编号：");
    if (resourceId.empty() || m_eof) return;

    m_lib.borrowResource(readerId, resourceId);
}

// 还书时结算罚款。
void ConsoleUI::doReturn() {
    header("归还资源");

    std::string readerId;
    if (isReader()) {
        readerId = m_current.getReaderId();
    } else {
        readerId = readLine("  读者编号：");
    }
    if (readerId.empty() || m_eof) return;

    m_lib.showReaderRecords(readerId);

    const std::string resourceId = readLine("\n  要归还的资源编号：");
    if (resourceId.empty() || m_eof) return;

    m_lib.returnResource(readerId, resourceId);
}

// 续借一次，成功后提示新的应还日。
void ConsoleUI::doRenew() {
    header("续借资源");

    std::string readerId;
    if (isReader()) {
        readerId = m_current.getReaderId();
    } else {
        readerId = readLine("  读者编号：");
    }
    if (readerId.empty() || m_eof) return;

    const std::string resourceId = readLine("  要续借的资源编号：");
    if (resourceId.empty() || m_eof) return;

    m_lib.renewResource(readerId, resourceId);
}

// 查询统计入口。
void ConsoleUI::queryMenu() {
    while (!m_eof && !m_quit) {
        header("查询与统计");

        std::cout << "   1. 关键字搜索（名称 / 编号 / 出版方）\n"
                  << "   2. 按类型浏览\n"
                  << "   3. 分类统计\n"
                  << "   4. 全馆资源一览表\n"
                  << "   0. 返回\n"
                  << kLine << "\n";

        switch (readInt("  请选择：", 0, 4)) {
            case 0: return;
            case 1: doSearch();     break;
            case 2: doBrowse();     break;
            case 3: doStatistics(); break;
            case 4:
                m_lib.showResourceList();
                pause();
                break;
            default: break;
        }
    }
}

// 查询与报表：浏览、搜索、统计、逾期、记录。

// 可以先按类型筛，结果交给表格输出。
void ConsoleUI::doBrowse() {
    header("浏览馆藏");
    std::cout << "   1. 全部    2. 一般图书    3. 杂志    4. 电子资源    5. 音像光盘    0. 返回\n";
    const int choice = readInt("  请选择：", 0, 5);
    if (choice == 0 || m_eof) return;

    // 类型名直接来自各派生类的虚函数，
    // 这里写的是"用户看到的分类"，代码里也用同一套名字，中间没有映射表。
    static const char* kTypes[] = { "", "一般图书", "杂志", "电子资源", "音像光盘" };

    if (choice == 1) {
        m_lib.showResourceList();
    } else {
        const std::vector<const BookBase*> hits = m_lib.filterByType(kTypes[choice]);
        std::cout << "\n  " << kTypes[choice] << " 共 " << hits.size() << " 种：\n";
        showResourceTable(hits);
    }
    pause();
}

// 名称、编号、出版方任一匹配即可。
void ConsoleUI::doSearch() {
    header("搜索资源");
    const std::string keyword = readLine("  关键字：");
    if (keyword.empty() || m_eof) return;

    const std::vector<const BookBase*> hits = m_lib.search(keyword);
    std::cout << "\n  命中 " << hits.size() << " 条：\n";
    showResourceTable(hits);
    pause();
}

// 直接调用 Library::showStatistics，界面层不重复计算，保证口径一致。
void ConsoleUI::doStatistics() {
    header("分类统计");
    m_lib.showStatistics();

    std::cout << "\n  读者构成：\n  ";
    int students = 0, teachers = 0;
    for (const Reader* r : m_lib.getReaders()) {
        if (r->getReaderType() == "学生") ++students;
        else if (r->getReaderType() == "教师") ++teachers;
    }
    std::cout << "学生 " << students << " 人 / 教师 " << teachers << " 人\n";
    pause();
}

// 记录与报表入口。
void ConsoleUI::recordMenu() {
    while (!m_eof && !m_quit) {
        header("记录与报表");

        std::cout << "   1. 全部借阅记录\n"
                  << "   2. 逾期清单（含罚款估算）\n"
                  << "   3. 某读者的借阅记录\n"
                  << "   0. 返回\n"
                  << kLine << "\n";

        switch (readInt("  请选择：", 0, 3)) {
            case 0: return;
            case 1: doAllRecords();    break;
            case 2: doOverdueReport(); break;
            case 3: {
                const std::string id = readLine("  读者编号：");
                m_lib.showReaderRecords(id);
                pause();
                break;
            }
            default: break;
        }
    }
}

// 全馆借阅记录。
void ConsoleUI::doAllRecords() {
    header("全部借阅记录");
    m_lib.showAllRecords();
    pause();
}

// 逾期清单，按天数降序。
void ConsoleUI::doOverdueReport() {
    header("逾期清单");

    const std::vector<OverdueItem> report = m_lib.getOverdueReport();
    if (report.empty()) {
        std::cout << "  暂无逾期记录。\n";
        return;
    }

    std::cout << "  " << text::padTo("读者", 12) << text::padTo("类型", 8)
              << text::padTo("资源", 28) << text::padTo("逾期天数", 12) << "罚款\n";
    std::cout << "  " << std::string(74, '-') << "\n";

    double totalFine = 0.0;
    for (const OverdueItem& item : report) {
        std::cout << "  " << text::padTo(text::clipTo(item.readerName, 10), 12)
                  << text::padTo(item.readerType, 8)
                  << text::padTo(text::clipTo(item.resourceTitle, 26), 28)
                  << text::padTo(std::to_string(item.overdueDays) + " 天", 12)
                  << text::money(item.fine) << "\n";
        totalFine += item.fine;
    }
    std::cout << "  " << std::string(74, '-') << "\n"
              << "  共 " << report.size() << " 条逾期，罚款合计 " << text::money(totalFine) << "\n";
    pause();
}

// 只查当前登录读者的记录。
void ConsoleUI::doMyRecords() {
    header("我的借阅记录");
    m_lib.showReaderRecords(m_current.getReaderId());
    pause();
}

// 从账号取 readerId 再查档案。
void ConsoleUI::doShowMyInfo() {
    header("我的信息");
    const Reader* me = m_lib.findReaderById(m_current.getReaderId());
    if (me == nullptr) {
        std::cout << "  [错误] 读者档案不存在。\n";
        return;
    }
    me->print();
    me->printRecords(m_lib.getToday());
    pause();
}

// 缴清欠款，提示金额。
void ConsoleUI::doPayFine() {
    header("缴纳罚款");
    Reader* me = m_lib.findReaderById(m_current.getReaderId());
    if (me == nullptr) return;

    if (me->getUnpaidFine() <= 0.0) {
        std::cout << "  当前没有未缴罚款。\n";
        return;
    }

    std::cout << "  未缴罚款：" << text::money(me->getUnpaidFine()) << "\n";
    if (!confirm("  确认缴纳全部罚款？(y/N)：")) {
        std::cout << "  [取消] 未缴纳。\n";
        return;
    }

    double paid = 0.0;
    if (me->payFine(paid)) {
        std::cout << "  [成功] 已缴纳 " << text::money(paid) << "，账户已结清。\n";
        m_lib.saveAll(m_storage);
    }
}

// 要输旧密码，改完提示重新登录。
void ConsoleUI::doChangeMyPassword() {
    header("修改密码");
    const std::string oldPlain = readLine("  当前密码：");
    const std::string newPlain = readLine("  新密码（6~20 位）：");
    const std::string repeat   = readLine("  再次输入新密码：");

    if (newPlain != repeat) {
        std::cout << "  [失败] 两次输入不一致。\n";
        return;
    }
    if (m_users.changePassword(m_current.getUsername(), oldPlain, newPlain)) {
        std::cout << "  [成功] 密码已修改，下次登录请使用新密码。\n";
        m_users.save(m_storage);
    } else {
        std::cout << "  [失败] 当前密码不正确，或新密码不符合规则（6~20 位）。\n";
    }
}

// 账号管理入口。
void ConsoleUI::accountMenu() {
    while (!m_eof && !m_quit) {
        header("账号管理");

        std::cout << "   1. 查看全部账号\n"
                  << "   2. 为读者开通账号\n"
                  << "   3. 删除账号\n"
                  << "   4. 重置密码（忘记密码时使用）\n"
                  << "   0. 返回\n"
                  << kLine << "\n";

        switch (readInt("  请选择：", 0, 4)) {
            case 0: return;
            case 1: m_users.printAll(); pause(); break;
            case 2: doAddAccount();     break;
            case 3: doRemoveAccount();  break;
            case 4: doResetPassword();  break;
            default: break;
        }
    }
}

// 账号：开通、删除、重置密码。

// 查用户名、查读者、查是否已绑定。
void ConsoleUI::doAddAccount() {
    header("为读者开通账号");

    m_lib.showAllReaders();
    const std::string readerId = readLine("\n  读者编号：");
    if (readerId.empty() || m_eof) return;

    const Reader* reader = m_lib.findReaderById(readerId);
    if (reader == nullptr) {
        std::cout << "  [失败] 未找到读者：" << readerId << "\n";
        return;
    }
    if (m_users.hasAccountForReader(readerId)) {
        std::cout << "  [失败] 该读者已经绑定过账号了。\n";
        return;
    }

    const std::string username = readLine("  登录用户名（3~16 位字母/数字/下划线）：");
    const std::string password = readLine("  初始密码（6~20 位）：");

    const Role role = (reader->getReaderType() == "教师") ? Role::TEACHER : Role::STUDENT;
    std::string error;
    if (m_users.addAccount(username, password, role, readerId, &error)) {
        std::cout << "  [成功] 账号 " << username << " 已开通（" << roleToText(role) << "）。\n";
        m_users.save(m_storage);
    } else {
        std::cout << "  [失败] " << error << "\n";
    }
}

// 不允许删除当前登录账号，否则会把自己踢下线。
void ConsoleUI::doRemoveAccount() {
    header("删除账号");
    const std::string username = readLine("  用户名：");
    if (username.empty() || m_eof) return;

    if (username == "admin") {
        std::cout << "  [失败] 内置管理员账号不能删除。\n";
        return;
    }
    if (!confirm("  确认删除账号 " + username + "？(y/N)：")) {
        std::cout << "  [取消] 未删除。\n";
        return;
    }

    if (m_users.removeAccount(username)) {
        std::cout << "  [成功] 账号已删除。\n";
        m_users.save(m_storage);
    } else {
        std::cout << "  [失败] 未找到该账号。\n";
    }
}

// 不用旧密码。
void ConsoleUI::doResetPassword() {
    header("重置密码");
    const std::string username = readLine("  用户名：");
    if (username.empty() || m_eof) return;

    if (m_users.find(username) == nullptr) {
        std::cout << "  [失败] 未找到该账号。\n";
        return;
    }
    const std::string password = readLine("  新密码（6~20 位）：");
    if (m_users.resetPassword(username, password)) {
        std::cout << "  [成功] 密码已重置。\n";
        m_users.save(m_storage);
    } else {
        std::cout << "  [失败] 新密码不符合规则（6~20 位）。\n";
    }
}

// 调系统日期，用来演示逾期。
void ConsoleUI::doSetDate() {
    header("系统设置 · 修改系统日期");
    std::cout << "  当前系统日期：" << m_lib.getToday().toString() << "\n"
              << "  【用途】逾期与罚款都按此日期计算。演示时把它往后调，\n"
              << "          就能立刻看到逾期效果，不必真等 30 天。\n";

    Date date;
    if (!readDate("  新日期（yyyy-mm-dd，回车取消）：", date)) {
        std::cout << "  [取消] 未修改。\n";
        return;
    }

    m_lib.setToday(date);
    std::cout << "  [成功] 系统日期已改为 " << date.toString() << "\n";
    m_lib.saveAll(m_storage);
}

// 手动落盘，业务和账号各存一次。
void ConsoleUI::doSave() {
    const bool okLib   = m_lib.saveAll(m_storage);
    const bool okUsers = m_users.save(m_storage);
    if (okLib && okUsers) {
        std::cout << "\n  [成功] 数据已保存到 " << m_storage.getDir() << " 目录。\n";
    } else {
        std::cout << "\n  [失败] 保存失败，请检查目录权限。\n";
    }
}

// 输入输出：读输入、打表格、暂停。

// getline 读一行并去空白，EOF 时置 m_eof。
std::string ConsoleUI::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        m_eof = true;
        return std::string();
    }
    return text::trim(line);
}

// 非法输入重新询问；输入结束返回越界值表示退出。
int ConsoleUI::readInt(const std::string& prompt, int lo, int hi) {
    while (!m_eof) {
        const std::string s = readLine(prompt);
        if (m_eof) return lo - 1;  // 用"越界值"表示输入结束

        int value = 0;
        if (text::toInt(s, value) && value >= lo && value <= hi) {
            return value;
        }
        std::cout << "  输入无效，请输入 " << lo << " ~ " << hi << " 之间的整数。\n";
    }
    return lo - 1;
}

// 空输入取默认值，非法输入重问。
int ConsoleUI::readIntAllowEmpty(const std::string& prompt, int defaultValue) {
    const std::string s = readLine(prompt);
    if (m_eof) return defaultValue;

    int value = 0;
    if (s.empty()) return defaultValue;
    if (text::toInt(s, value) && value > 0) return value;

    std::cout << "  输入无效，改用默认值 " << defaultValue << "。\n";
    return defaultValue;
}

// 用 strtod 解析并确认整段被消耗，越界或格式错误都重新输入。
double ConsoleUI::readDouble(const std::string& prompt, double lo, double hi) {
    while (!m_eof) {
        const std::string s = readLine(prompt);
        if (m_eof) return lo;

        double value = 0.0;
        if (text::toDouble(s, value) && value >= lo && value <= hi) {
            return value;
        }
        std::cout << "  输入无效，请输入 " << lo << " ~ " << hi << " 之间的数字。\n";
    }
    return lo;
}

// 解析失败重问，回车取消。
bool ConsoleUI::readDate(const std::string& prompt, Date& out) {
    while (!m_eof) {
        const std::string s = readLine(prompt);
        if (m_eof || s.empty()) return false;

        bool ok = false;
        const Date date = Date::fromString(s, &ok);
        if (ok) {
            out = date;
            return true;
        }

        std::cout << "  日期格式不正确，应为 yyyy-mm-dd（如 "
                  << m_lib.getToday().toString() << "）。\n";
    }
    return false;
}

// 只认 y/n。
bool ConsoleUI::confirm(const std::string& prompt) {
    const std::string s = readLine(prompt);
    if (m_eof) return false;
    return s == "y" || s == "Y" || s == "yes" || s == "是";
}

// 固定宽度的标题框。
void ConsoleUI::header(const std::string& title) const {
    std::cout << "\n============================================================\n"
              << "  " << title << "\n"
              << "============================================================\n";
}

// 交互式终端才等回车，重定向时直接跳过。
void ConsoleUI::pause() const {
    // 重定向输入时不阻塞，否则自动化测试会卡在这里。
    if (!LIB_ISATTY()) return;
    std::cout << "\n  按回车键继续...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

// 当前登录者与角色。
void ConsoleUI::showCurrentUser() const {
    if (isAdmin()) {
        std::cout << "  当前用户：" << m_current.getUsername() << "（管理员）"
                  << "    系统日期：" << m_lib.getToday().toString() << "\n"
                  << kLine << "\n";
        return;
    }

    const Reader* me = m_lib.findReaderById(m_current.getReaderId());
    if (me != nullptr) {
        std::cout << "  当前用户：" << me->getName() << "（" << me->getReaderType() << "）"
                  << "  " << me->getIdLabel() << " " << me->getId()
                  << "  |  已借 " << me->getBorrowedCount() << "/" << me->getMaxBorrow();
        if (me->getUnpaidFine() > 0) {
            std::cout << "  |  未缴罚款 " << text::money(me->getUnpaidFine());
        }
        std::cout << "\n" << kLine << "\n";
    }
}

// 定宽表格，超长先截断再补白。
void ConsoleUI::showResourceTable(const std::vector<const BookBase*>& list) const {
    if (list.empty()) {
        std::cout << "  （没有符合条件的资源）\n";
        return;
    }

    std::cout << "  " << text::padTo("序号", 6) << text::padTo("类型", 10)
              << text::padTo("编号", 24) << text::padTo("名称", 30)
              << text::padTo("可借/总量", 12) << "状态\n";
    std::cout << "  " << std::string(90, '-') << "\n";

    for (std::size_t i = 0; i < list.size(); ++i) {
        const BookBase* r = list[i];
        std::cout << "  " << text::padTo(std::to_string(i + 1) + ".", 6)
                  << text::padTo(r->getTypeName(), 10)
                  << text::padTo(text::clipTo(r->getId(), 22), 24)
                  << text::padTo(text::clipTo(r->getTitle(), 28), 30)
                  << text::padTo(std::to_string(r->getAvailableCount()) + "/" +
                                 std::to_string(r->getTotalCount()), 12)
                  << r->getStatusText() << "\n";
    }
}