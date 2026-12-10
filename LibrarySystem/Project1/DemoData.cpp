// DemoData.cpp - 首次运行时写入的示例数据。
// 认识所有具体类，被 main 在首次运行时调用。

#include "Library.h"

#include "Book.h"
#include "Magazine.h"
#include "EResource.h"
#include "VideoDisc.h"
#include "Student.h"
#include "Teacher.h"

#include <iostream>
#include <sstream>

// 首次运行的示例数据：10 种馆藏、5 位读者、5 条记录。
// 日期都按“今天”往前推，不写死某一天，什么时候跑都能看到逾期案例。
//
// 这个函数要 new 出四种资源和两种读者，必然认识所有具体类，所以单独放一个
// 编译单元；Library.cpp 因此仍然只依赖两个抽象基类。
void seedDemoData(Library& library) {
    // 初始化时不要刷屏：把 cout 的缓冲区临时换成一段内存字符串流，
    // 作用域结束时自动换回来。原理见 ConsoleUI 里的说明。
    std::ostringstream sink;
    std::streambuf* old = std::cout.rdbuf(sink.rdbuf());

    // 馆藏
    library.addResource(new Book("C++程序设计（第4版）", "978-7-111-12345-6", "机械工业出版社",
                         "王明", 59.00, 520, 3));
    library.addResource(new Book("算法导论（第3版）", "9787111407010", "机械工业出版社",
                         "Cormen", 128.00, 780, 2));
    library.addResource(new Book("数据结构（C++语言版）", "978-7-302-12345-6", "清华大学出版社",
                         "邓俊辉", 49.50, 480, 2));
    library.addResource(new Book("深入理解计算机系统", "978-7-111-54493-7", "机械工业出版社",
                         "Bryant", 139.00, 737, 1));

    library.addResource(new Magazine("计算机学报", "0254-4164", "科学出版社", 2026, 9, 60.00, 5));
    library.addResource(new Magazine("读者", "1005-1805", "读者出版传媒", 2026, 18, 8.00, 10));

    library.addResource(new EResource("IEEE Trans. on Software Engineering",
                              "10.1109/TSE.2026.001", "IEEE Xplore",
                              "PDF", 12.5, 5,
                              "https://ieeexplore.ieee.org/xpl/RecentIssue.jsp"));
    library.addResource(new EResource("中国知网·计算机学报全文库",
                              "CNKI-JSJ-2026", "中国知网",
                              "PDF", 8.0, 10,
                              "https://kns.cnki.net/"));

    library.addResource(new VideoDisc("大国重器（纪录片）", "CN-A01-24-00001",
                              "中国唱片集团", "DVD", 150, "国语", 3));
    library.addResource(new VideoDisc("地球脉动 II", "US-B02-25-00007",
                              "BBC Worldwide", "BD", 300, "英语", 2));

    // 读者
    library.addReader(new Student("2025001", "张明", "计算机科学与技术学院", "2025级", 5));
    library.addReader(new Student("2025002", "李思", "计算机科学与技术学院", "2025级", 5));
    library.addReader(new Student("2025003", "王雨", "数理学院", "2024级", 5));
    library.addReader(new Teacher("T1001", "陈老师", "计算机科学与技术学院", "副教授", 10));
    library.addReader(new Teacher("T1002", "刘老师", "外国语学院", "讲师", 10));

    // 借阅记录（相对今天生成）
    // 张明 45 天前借了《C++程序设计》，借期 30 天 → 已逾期 15 天
    library.borrowResource("2025001", "978-7-111-12345-6", library.getToday().addDays(-45));
    // 张明 2 天前借了《计算机学报》，借期 7 天 → 还剩 5 天
    library.borrowResource("2025001", "0254-4164", library.getToday().addDays(-2));
    // 李思 3 天前借了 IEEE 电子资源，借期 15 天 → 还剩 12 天
    library.borrowResource("2025002", "10.1109/TSE.2026.001", library.getToday().addDays(-3));
    // 陈老师（教师）1 天前借了光盘，借期 3 天 → 还剩 2 天
    library.borrowResource("T1001", "CN-A01-24-00001", library.getToday().addDays(-1));

    // 王雨 60 天前借《算法导论》（借期 30 天，应还日为 30 天前），
    // 25 天前才还 → 逾期 5 天，罚款 5 × 0.5 = 2.50 元（未缴）
    library.borrowResource("2025003", "9787111407010", library.getToday().addDays(-60));
    library.returnResource("2025003", "9787111407010", library.getToday().addDays(-25));

    // 恢复标准输出（前面所有日志都被吸进 sink，丢掉了）。
    std::cout.rdbuf(old);
}
