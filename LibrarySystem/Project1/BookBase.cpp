// BookBase.cpp - 抽象基类实现：数量操作、状态刷新、信息输出与序列化。
// 被 Library 多态持有，四类资源都从这里派生。

#include "BookBase.h"

#include "TextUtil.h"

#include <iostream>
#include <sstream>

// 只在本文件使用的小工具：按显示宽度补白。
// 中文占 2 个显示列宽但占 3 个字节，直接 std::setw 会让
// "ISBN    ：" 和 "访问编号：" 这两行的冒号对不齐。
// 放在匿名 namespace 里，不污染其他编译单元。
namespace {
    int displayWidth(const std::string& s) {
        int w = 0;
        for (size_t i = 0; i < s.size(); ) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c < 0x80)              { w += 1; i += 1; }  // ASCII
            else if ((c >> 5) == 0x6)  { w += 1; i += 2; }  // 2 字节
            else if ((c >> 4) == 0xE)  { w += 2; i += 3; }  // 3 字节（中文）
            else if ((c >> 3) == 0x1E) { w += 2; i += 4; }  // 4 字节
            else                       { w += 1; i += 1; }
        }
        return w;
    }

    std::string padTo(const std::string& s, int width) {
        int w = displayWidth(s);
        std::string r = s;
        r.append(static_cast<size_t>(w < width ? width - w : 0), ' ');
        return r;
    }
}

// 构造与析构：空对象按“下架”处理，借不出去。

BookBase::BookBase()
    : m_id("")
    , m_title("未知资源")
    , m_publisher("未知出版方")
    , m_totalCount(0)
    , m_availableCount(0)
    , m_status(ResourceStatus::OFFLINE)  // 空资源视为下架，防止被误借
{
}

BookBase::BookBase(const std::string& id,
                   const std::string& title,
                   const std::string& publisher,
                   int                totalCount)
    : m_id(id)
    , m_title(title)
    , m_publisher(publisher)
    , m_totalCount(totalCount < 0 ? 0 : totalCount)  // 防御：不能为负
    , m_availableCount(totalCount < 0 ? 0 : totalCount)  // 新入库全部在架
    , m_status(ResourceStatus::AVAILABLE)
{
    refreshStatus();
}

BookBase::~BookBase() {
}

// 默认“件”，派生类各覆盖。
std::string BookBase::getUnitName() const {
    return "件";  // 中性默认值 —— 派生类都会覆盖它
}

// 状态是数据，做成普通函数就够。
std::string BookBase::getStatusText() const {
    switch (m_status) {
        case ResourceStatus::AVAILABLE:     return "在馆可借";
        case ResourceStatus::BORROWED_OUT:  return "已全部借出";
        case ResourceStatus::OFFLINE:       return "已下架/停用";
    }
    return "未知";
}

// 改名称，空值拒绝。
bool BookBase::setTitle(const std::string& title) {
    if (title.empty()) return false;  // 名称不能为空
    m_title = title;
    return true;
}

// 改出版方，空值拒绝。
bool BookBase::setPublisher(const std::string& publisher) {
    if (publisher.empty()) return false;
    m_publisher = publisher;
    return true;
}

// 借还规则四类资源一样，放基类复用，不做虚函数。

// 可借则减一，再刷新状态。
bool BookBase::borrowOne() {
    if (!isAvailable()) return false;  // 已下架或已借完都不行
    --m_availableCount;
    refreshStatus();
    return true;
}

// 已下架或已满不许还。
bool BookBase::returnOne() {
    if (m_status == ResourceStatus::OFFLINE) return false;  // 已下架的不能还
    if (m_availableCount >= m_totalCount) return false;  // 防止"凭空归还"
    ++m_availableCount;
    refreshStatus();
    return true;
}

// 总量与可借数一起加。
bool BookBase::addCopies(int n) {
    if (n <= 0) return false;
    if (m_status == ResourceStatus::OFFLINE) return false;  // 已下架的不再补货
    m_totalCount     += n;
    m_availableCount += n;
    refreshStatus();
    return true;
}

// 最多减到可借数归零。
bool BookBase::removeCopies(int n) {
    if (n <= 0) return false;
    if (n > m_availableCount) return false;  // 最多减到"可借数归零"
    m_totalCount     -= n;
    m_availableCount -= n;
    refreshStatus();
    return true;
}

// 下架后不会再被改回可借。
bool BookBase::setOffline() {
    m_status = ResourceStatus::OFFLINE;  // 下架是人工决策，不会被 refreshStatus 改回
    return true;
}

// 由可借数推导。
void BookBase::refreshStatus() {
    if (m_status == ResourceStatus::OFFLINE) return;
    m_status = (m_availableCount > 0) ? ResourceStatus::AVAILABLE
                                      : ResourceStatus::BORROWED_OUT;
}

// 基类写公共字段，末尾补特有字段。
std::string BookBase::serialize() const {
    std::ostringstream os;
    // 字符串字段都清洗；第 7 位存 0/1 表示下架。
    os << getTypeTag()                      << '|'
       << text::cleanField(m_id)            << '|'
       << text::cleanField(m_title)         << '|'
       << text::cleanField(m_publisher)     << '|'
       << m_totalCount                      << '|'
       << m_availableCount                  << '|'
       << (m_status == ResourceStatus::OFFLINE ? 1 : 0) << '|'
       << serializeDetail();  // 虚函数：派生类补上自己那几项
    return os.str();
}

// 直接赋值，不走借还接口，保留读盘时“总量 3、可借 1”这种中间态。
void BookBase::restoreFromStorage(int totalCount, int availableCount, bool offline) {
    m_totalCount     = (totalCount < 0) ? 0 : totalCount;
    m_availableCount = (availableCount < 0) ? 0 : availableCount;
    if (m_availableCount > m_totalCount) {
        m_availableCount = m_totalCount;  // 数据自相矛盾时，以总量为准
    }

    if (offline) {
        m_status = ResourceStatus::OFFLINE;
    } else {
        m_status = ResourceStatus::AVAILABLE;
        refreshStatus();  // 由可借数推导"在馆 / 已借完"
    }
}

// 先打公共字段，再补特有字段。
void BookBase::printInfo() const {
    // 标签补齐到 12 显示列，冒号才对得齐；
    // 不能用 setw，它按字节算。
    const int L = 12;

    std::cout << "----------------------------------------\n"
              << padTo("资源类型", L)     << "：" << getTypeName() << '\n'  // 虚：对象自己回答
              << padTo(getIdentifierLabel(), L) << "："  // 虚：ISBN / ISSN / 访问编号 / ISRC
              << (m_id.empty() ? std::string("（未登记）")
                               : m_id + (isIdentifierValid() ? "  [格式合法]"
                                                             : "  [格式非法]"))  // 虚：校验规则
              << '\n'
              << padTo("名称", L)         << "：" << m_title << '\n'
              << padTo("出版/提供方", L)  << "：" << m_publisher << '\n'
              << padTo("馆藏总量", L)     << "：" << m_totalCount << ' ' << getUnitName() << '\n'  // 虚：本/册/份/张
              << padTo("可借数量", L)     << "：" << m_availableCount << ' ' << getUnitName() << '\n'
              << padTo("状态", L)         << "：" << getStatusText() << '\n'
              << padTo("借阅期限", L)     << "：" << getBorrowDays() << " 天\n";  // 虚：30/7/15/3

    printDetail();

    std::cout << "----------------------------------------\n";
}
