#pragma once

#include <string>

// 日期类。
//
// 设计要点：内部只存年、月、日，比较和加减时先通过 toDays 换算成
// “自 1970-01-01 起的天数”，把日期运算退化成整数运算，
// 不必处理跨月、闰年这些分支。
//
// 与 BorrowRecord 是组合关系：一条记录内嵌借出日和应还日两个 Date。
class Date {
public:
    Date();
    Date(int year, int month, int day);

    int getYear()  const { return m_year; }
    int getMonth() const { return m_month; }
    int getDay()   const { return m_day; }

    // 修改年月日。
    bool setDate(int year, int month, int day);

    static bool isLeapYear(int year);
    static int  daysInMonth(int year, int month);
    static bool isValidDate(int year, int month, int day);  // 返回当月天数

    // 换算成自 1970-01-01 起的天数序号。
    long long toDays() const;

    // 计算从本日期到 other 相差的天数。
    long long daysBetween(const Date& other) const;

    // 返回 n 天后的日期。
    Date addDays(int n) const;
    bool isValid() const;

    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const { return !(*this == other); }
    bool operator<(const Date& other) const;

    // 解析 yyyy-mm-dd 格式的日期。
    static Date fromString(const std::string& text, bool* ok = nullptr);

    // 取本机当前日期。
    static Date today();

    std::string toString() const;  // 格式化成 yyyy-mm-dd
    void print() const;  // 打印成 yyyy-mm-dd

private:
    int m_year;
    int m_month;
    int m_day;
};
