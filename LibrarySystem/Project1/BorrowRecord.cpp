// BorrowRecord.cpp - 借阅记录实现：逾期计算、罚款、续借与序列化。
// 挂在 Reader 名下，内部两个 Date 是组合成员。

#include "BorrowRecord.h"

#include "TextUtil.h"

#include <iostream>
#include <iomanip>
#include <vector>

// 构造：借出时算应还日，读盘时原样填。

BorrowRecord::BorrowRecord()
    : m_resourceId("")
    , m_resourceTitle("")
    , m_borrowDate()
    , m_dueDate()
    , m_returned(true)  // 空记录视为"已完成"，不会被误算成未还
    , m_renewCount(0)
{
}

BorrowRecord::BorrowRecord(const std::string& resourceId,
                           const std::string& resourceTitle,
                           const Date&        borrowDate,
                           int                borrowDays)
    : m_resourceId(resourceId)
    , m_resourceTitle(resourceTitle)
    , m_borrowDate(borrowDate)
    , m_dueDate(borrowDate.addDays(borrowDays > 0 ? borrowDays : 30))
    , m_returned(false)
    , m_renewCount(0)
{
}

BorrowRecord::BorrowRecord(const std::string& resourceId,
                           const std::string& resourceTitle,
                           const Date&        borrowDate,
                           const Date&        dueDate,
                           bool               returned,
                           int                renewCount)
    : m_resourceId(resourceId)
    , m_resourceTitle(resourceTitle)
    , m_borrowDate(borrowDate)
    , m_dueDate(dueDate)
    , m_returned(returned)
    , m_renewCount(renewCount < 0 ? 0 : renewCount)
{
}

// 逾期与罚款：算天数、算金额。

// 已还不算；应还日到今天大于 0 才算。
bool BorrowRecord::isOverdue(const Date& today) const {
    if (m_returned) return false;  // 已还，不存在逾期
    return m_dueDate.daysBetween(today) > 0;  // 应还日 → 今天 > 0 天 → 超期
}

// 没逾期返回 0。
int BorrowRecord::getOverdueDays(const Date& today) const {
    if (!isOverdue(today)) return 0;
    return static_cast<int>(m_dueDate.daysBetween(today));
}

// 天数 × 每日单价。
double BorrowRecord::getFine(const Date& today, double finePerDay) const {
    return getOverdueDays(today) * finePerDay;
}

// 应还日顺延，最多续一次。
bool BorrowRecord::renewOnce(int days) {
    if (m_returned)            return false;
    if (m_renewCount >= 1)     return false;
    if (days <= 0)             return false;

    m_dueDate = m_dueDate.addDays(days);
    ++m_renewCount;
    return true;
}

// 7 个字段，读者编号由调用方传入。
std::string BorrowRecord::serialize(const std::string& readerId) const {
    return text::cleanField(readerId)                       + "|" +
           text::cleanField(m_resourceId)                   + "|" +
           text::cleanField(m_resourceTitle)                + "|" +
           m_borrowDate.toString()                          + "|" +
           m_dueDate.toString()                             + "|" +
           (m_returned ? "1" : "0")                         + "|" +
           std::to_string(m_renewCount);
}

// 解析一行记录，字段数或日期不对就返回 false。
bool BorrowRecord::parse(const std::string& line, std::string& readerId, BorrowRecord& out) {
    const std::vector<std::string> f = text::split(line, '|');
    if (f.size() < 7) return false;

    bool okBorrow = false;
    bool okDue    = false;
    const Date borrowDate = Date::fromString(f[3], &okBorrow);
    const Date dueDate    = Date::fromString(f[4], &okDue);
    if (!okBorrow || !okDue) return false;  // 日期坏了，整条记录丢弃

    int renewCount = 0;
    if (!text::toInt(f[6], renewCount)) renewCount = 0;

    readerId = f[0];
    out = BorrowRecord(f[1], f[2], borrowDate, dueDate, f[5] == "1", renewCount);
    return true;
}

// 输出：已还和未还两种格式。

// 已还和未还是两种格式，逾期附罚款。
void BorrowRecord::print(const Date& today) const {
    std::cout << "    资源名称: " << (m_resourceTitle.empty() ? "（未登记）" : m_resourceTitle) << '\n'
              << "    资源编号: " << m_resourceId << '\n'
              << "    借出日期: " << m_borrowDate.toString() << '\n'
              << "    应还日期: " << m_dueDate.toString()
              << (m_renewCount > 0 ? "（已续借）" : "") << '\n'
              << "    状态    : ";
    if (m_returned) {
        std::cout << "已归还\n";
    } else if (isOverdue(today)) {
        std::cout << "未归还【已逾期 " << getOverdueDays(today) << " 天，"
                  << "罚款 " << text::money(getFine(today)) << "】\n";
    } else {
        const long long left = today.daysBetween(m_dueDate);  // 今天 → 应还日 = 剩余天数
        std::cout << "借阅中（还剩 " << left << " 天到期）\n";
    }
}
