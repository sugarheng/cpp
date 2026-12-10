// Date.cpp - 日期实现：闰年判断、天数换算、日期加减与解析。
// 被 BorrowRecord 组合，界面层也用它算日期。

#include "Date.h"

#include <iostream>
#include <iomanip>  // setw / setfill，用于把 9 月补成 "09"
#include <cstdio>  // snprintf
#include <ctime>

// 构造：非法日期退回默认值。

Date::Date()
    : m_year(2026), m_month(1), m_day(1)
{
}

Date::Date(int year, int month, int day)
    : m_year(2026), m_month(1), m_day(1)
{
    setDate(year, month, day);
}

// 修改与校验：非法值不落地。

// 先校验再赋值，非法不改原值。
bool Date::setDate(int year, int month, int day) {
    if (!isValidDate(year, month, day)) return false;  // 非法就不动
    m_year  = year;
    m_month = month;
    m_day   = day;
    return true;
}

// 四年一闰、百年不闰、四百年再闰。
bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// 查表取天数，2 月按闰年单独修正。
int Date::daysInMonth(int year, int month) {
    if (month < 1 || month > 12) return 0;
    static const int days[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month == 2 && isLeapYear(year)) return 29;  // 闰年 2 月 29 天
    return days[month];
}

// 年份限 1900~2200，日数不能超过当月天数。
bool Date::isValidDate(int year, int month, int day) {
    if (year < 1900 || year > 2200) return false;  // 限定合理年份范围
    if (month < 1 || month > 12)    return false;
    if (day < 1 || day > daysInMonth(year, month)) return false;
    return true;
}

// 当前年月日是否合法。
bool Date::isValid() const {
    return isValidDate(m_year, m_month, m_day);
}

// 日期运算的核心是 toDays：把公历日期换算成天数序号。
// 算法来自 Howard Hinnant 的 days_from_civil，把 3 月当作一年之始，
// 使闰日落在年末，从而避免分段判断闰年。
static long long daysFromCivil(int y, int m, int d) {
    y -= (m <= 2) ? 1 : 0;  // 把1、2月算作上一年
    const long long era = (y >= 0 ? y : y - 399) / 400;  // 所属的"400年周期"序号
    const unsigned  yoe = static_cast<unsigned>(y - era * 400);  // 周期内第几年 [0,399]
    const unsigned  doy = (153u * (m + (m > 2 ? -3 : 9)) + 2u) / 5u + d - 1u;  // 年内第几天
    const unsigned  doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;  // 周期内第几天
    return era * 146097LL + static_cast<long long>(doe) - 719468LL;  // 减去到1970-01-01的偏移
}

// 天数还原成日期。
static void civilFromDays(long long z, int& y, int& m, int& d) {
    z += 719468LL;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned  doe = static_cast<unsigned>(z - era * 146097);
    const unsigned  yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    y = static_cast<int>(yoe) + static_cast<int>(era) * 400;
    const unsigned  doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const unsigned  mp  = (5u * doy + 2u) / 153u;
    d = static_cast<int>(doy - (153u * mp + 2u) / 5u) + 1;
    m = static_cast<int>(mp) + (mp < 10 ? 3 : -9);
    y += (m <= 2) ? 1 : 0;
}

// 换算成天数序号，比较和相减都靠它。
long long Date::toDays() const {
    return daysFromCivil(m_year, m_month, m_day);
}

// other - this，正数表示 other 在后。
long long Date::daysBetween(const Date& other) const {
    return other.toDays() - toDays();
}

// 转天数再加，不用手写进位。
Date Date::addDays(int n) const {
    long long z = toDays() + n;
    int y, m, d;
    civilFromDays(z, y, m, d);
    return Date(y, m, d);
}

bool Date::operator==(const Date& other) const {
    return m_year == other.m_year && m_month == other.m_month && m_day == other.m_day;
}

bool Date::operator<(const Date& other) const {
    return toDays() < other.toDays();
}

// 严格解析 yyyy-mm-dd，失败 ok=false。
Date Date::fromString(const std::string& text, bool* ok) {
    if (ok != nullptr) *ok = false;

    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return Date();
    }
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (text[i] < '0' || text[i] > '9') return Date();
    }

    const int y = std::stoi(text.substr(0, 4));
    const int m = std::stoi(text.substr(5, 2));
    const int d = std::stoi(text.substr(8, 2));
    if (!isValidDate(y, m, d)) {
        return Date();  // 2026-02-30 这种，直接拒绝
    }

    if (ok != nullptr) *ok = true;
    return Date(y, m, d);
}

// Windows 用 localtime_s，其他平台 localtime。
Date Date::today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};

#if defined(_MSC_VER)
    localtime_s(&local, &now);
#else
    local = *std::localtime(&now);
#endif

    return Date(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}

// 补零成 yyyy-mm-dd。
std::string Date::toString() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", m_year, m_month, m_day);
    return std::string(buf);
}

// 打印 toString。
void Date::print() const {
    std::cout << toString();
}
