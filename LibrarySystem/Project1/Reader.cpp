// Reader.cpp - 借阅人实现：借还、续借、逾期统计、罚款与序列化。
// 被 Library 持有；借书时借用 BookBase*，记录存在自己身上。

#include "Reader.h"

#include "TextUtil.h"

#include <iomanip>
#include <iostream>
#include <sstream>

Reader::Reader()
    : m_id("")
    , m_name("未知读者")
    , m_department("")
    , m_maxBorrow(5)
    , m_unpaidFine(0.0)
{
}

Reader::Reader(const std::string& id,
                       const std::string& name,
                       const std::string& department,
                       int                maxBorrow)
    : m_id(id)
    , m_name(name)
    , m_department(department)
    , m_maxBorrow(maxBorrow > 0 ? maxBorrow : 5)
    , m_unpaidFine(0.0)
{
}

Reader::~Reader() {
}

// 数未归还的记录，不另存计数器。
int Reader::getBorrowedCount() const {
    int count = 0;
    for (const BorrowRecord& r : m_records) {
        if (!r.isReturned()) ++count;
    }
    return count;
}

// 是否正持有，挡重复借阅。
bool Reader::hasBorrowedResource(const std::string& resourceId) const {
    return findActiveRecord(resourceId) >= 0;
}

// 找未归还的那条，没有返回 -1。
int Reader::findActiveRecord(const std::string& resourceId) const {
    for (std::size_t i = 0; i < m_records.size(); ++i) {
        if (!m_records[i].isReturned() && m_records[i].getResourceId() == resourceId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// 改姓名，空值拒绝。
bool Reader::setName(const std::string& name) {
    if (name.empty()) return false;
    m_name = name;
    return true;
}

// 改院系，允许为空。
bool Reader::setDepartment(const std::string& department) {
    if (department.empty()) return false;
    m_department = department;
    return true;
}

// 额度不能低于已借数量。
bool Reader::setMaxBorrow(int maxBorrow) {
    if (maxBorrow < getBorrowedCount()) return false;
    if (maxBorrow <= 0)                 return false;
    m_maxBorrow = maxBorrow;
    return true;
}

// 借还：借书、还书、续借。

// 依次检查指针、权限、状态、额度、重复借阅。
bool Reader::borrowBook(BookBase* resource, const Date& today) {
    // 资源指针为空
    if (resource == nullptr) {
        std::cout << "  [失败] 资源指针为空。\n";
        return false;
    }

    // 是否允许借这类资源
    if (!canBorrowResource(resource)) {
        std::cout << "  [失败] " << getReaderType() << "（" << m_name << "）无权借阅"
                  << resource->getTypeName() << "《" << resource->getTitle() << "》。\n"
                  << "         该资源仅对特定读者类型开放（例如音像光盘仅限教师）。\n";
        return false;
    }

    // 资源当前是否可借
    if (!resource->isAvailable()) {
        std::cout << "  [失败] " << resource->getTypeName() << "《" << resource->getTitle()
                  << "》当前无可借" << resource->getUnitName()
                  << "（馆藏 " << resource->getTotalCount()
                  << "，" << resource->getStatusText() << "）。\n";
        return false;
    }

    // 借阅额度是否还有剩余
    if (!canBorrowMore()) {
        std::cout << "  [失败] " << m_name << " 已达借阅上限（"
                  << getBorrowedCount() << "/" << m_maxBorrow << "）。\n";
        return false;
    }

    // 不能重复借同一种资源
    if (hasBorrowedResource(resource->getId())) {
        std::cout << "  [失败] " << m_name << " 已借了《"
                  << resource->getTitle() << "》且尚未归还。\n";
        return false;
    }

    // 全部通过才改双方状态。
    resource->borrowOne();  // 资源可借数 -1

    const int days = resource->getBorrowDays();
    m_records.push_back(BorrowRecord(resource->getId(), resource->getTitle(), today, days));

    const BorrowRecord& record = m_records.back();

    std::cout << "  [成功] " << m_name << "（" << getReaderType() << "）借出 "
              << resource->getTypeName() << "《" << resource->getTitle() << "》\n"
              << "         借出日期 " << today.toString()
              << "，借期 " << days << " 天，应还日期 "
              << record.getDueDate().toString() << "。\n"
              << "         当前已借 " << getBorrowedCount() << "/" << m_maxBorrow
              << "；该资源可借余量 " << resource->getAvailableCount()
              << ' ' << resource->getUnitName() << "。\n";
    return true;
}

// 先结算罚款再标记归还，顺序不能反。
bool Reader::returnBook(BookBase* resource, const Date& today) {
    if (resource == nullptr) {
        std::cout << "  [失败] 资源指针为空。\n";
        return false;
    }

    const int idx = findActiveRecord(resource->getId());
    if (idx < 0) {
        std::cout << "  [失败] " << m_name << " 没有借《"
                  << resource->getTitle() << "》的记录，无法归还。\n";
        return false;
    }

    // 归还前先结算
    const bool   overdue = m_records[idx].isOverdue(today);
    const int    days    = m_records[idx].getOverdueDays(today);
    const double fine    = m_records[idx].getFine(today);

    // 改双方状态
    resource->returnOne();
    m_records[idx].markReturned();
    if (fine > 0) m_unpaidFine += fine;  // 罚款记账，可在"我的信息"里查看

    std::cout << "  [成功] " << m_name << " 归还 " << resource->getTypeName()
              << "《" << resource->getTitle() << "》，归还日期 " << today.toString() << "。\n";
    if (overdue) {
        std::cout << "         逾期 " << days << " 天，产生罚款 " << text::money(fine)
                  << "（累计未缴 " << text::money(m_unpaidFine) << "）。\n";
    } else {
        std::cout << "         按期归还，无罚款。\n";
    }
    std::cout << "         当前已借 " << getBorrowedCount() << "/" << m_maxBorrow
              << "；该资源可借余量 " << resource->getAvailableCount()
              << ' ' << resource->getUnitName() << "。\n";
    return true;
}

// 逾期不许续借，否则靠续借就能洗掉逾期。
bool Reader::renewBook(BookBase* resource, const Date& today) {
    if (resource == nullptr) {
        std::cout << "  [失败] 资源指针为空。\n";
        return false;
    }

    const int idx = findActiveRecord(resource->getId());
    if (idx < 0) {
        std::cout << "  [失败] " << m_name << " 没有借《"
                  << resource->getTitle() << "》，无法续借。\n";
        return false;
    }

    if (m_records[idx].isOverdue(today)) {
        std::cout << "  [失败] 《" << resource->getTitle()
                  << "》已逾期 " << m_records[idx].getOverdueDays(today)
                  << " 天，请先归还并缴纳罚款。\n";
        return false;
    }
    if (!m_records[idx].canRenew()) {
        std::cout << "  [失败] 《" << resource->getTitle() << "》已续借过一次，不能再次续借。\n";
        return false;
    }

    const int days = resource->getBorrowDays();
    if (!m_records[idx].renewOnce(days)) {
        std::cout << "  [失败] 续借未成功。\n";
        return false;
    }

    std::cout << "  [成功] 《" << resource->getTitle() << "》续借 " << days
              << " 天，新的应还日期 " << m_records[idx].getDueDate().toString() << "。\n";
    return true;
}

// 逾期与罚款：算天数、算金额、收钱。

// 收集本人逾期，供全馆报表汇总。
std::vector<Reader::OverdueInfo> Reader::getOverdueInfos(const Date& today,
                                                                 double finePerDay) const {
    std::vector<OverdueInfo> result;
    for (const BorrowRecord& r : m_records) {
        if (r.isOverdue(today)) {
            OverdueInfo info;
            info.resourceId    = r.getResourceId();
            info.resourceTitle = r.getResourceTitle();
            info.overdueDays   = r.getOverdueDays(today);
            info.fine          = r.getFine(today, finePerDay);
            result.push_back(info);
        }
    }
    return result;
}

// 一次缴清；没欠款返回 false。
bool Reader::payFine(double& paid) {
    if (m_unpaidFine <= 0.0) {
        paid = 0.0;
        return false;
    }
    paid = m_unpaidFine;
    m_unpaidFine = 0.0;
    return true;
}

// 序列化：拼一行写盘，读盘由工厂分派。

// 一行存盘文本，记录由 Library 另存。
std::string Reader::serialize() const {
    std::ostringstream os;
    os << getTypeTag()                      << '|'
       << text::cleanField(m_id)            << '|'
       << text::cleanField(m_name)          << '|'
       << text::cleanField(m_department)    << '|'
       << m_maxBorrow                       << '|'
       << std::fixed << std::setprecision(2) << m_unpaidFine << '|'
       << serializeDetail();
    return os.str();
}

// 先打公共字段，再调 printDetail。
void Reader::print() const {
    std::cout << "----------------------------------------\n"
              << text::padTo("读者类型", 10) << "：" << getReaderType() << '\n'
              << text::padTo(getIdLabel(), 10) << "：" << m_id << '\n'
              << text::padTo("姓名", 10) << "：" << m_name << '\n'
              << text::padTo("院系", 10) << "：" << m_department << '\n';
    printDetail();  // 多态：学生打年级、教师打职称
    std::cout << text::padTo("借阅上限", 10) << "：" << m_maxBorrow << " 种\n"
              << text::padTo("当前已借", 10) << "：" << getBorrowedCount() << " 种"
              << "（还可借 " << getRemainingQuota() << " 种）\n";

    if (m_unpaidFine > 0.0) {
        std::cout << text::padTo("未缴罚款", 10) << "：" << text::money(m_unpaidFine) << '\n';
    }
    std::cout << "----------------------------------------\n";
}

// 基类只有编号和院系。
void Reader::printDetail() const {
}

// 逐条打印，传今天才能算逾期。
void Reader::printRecords(const Date& today) const {
    if (m_records.empty()) {
        std::cout << "  （暂无借阅记录）\n";
        return;
    }
    for (std::size_t i = 0; i < m_records.size(); ++i) {
        std::cout << "  记录 " << (i + 1) << "：\n";
        m_records[i].print(today);
    }
}
