// Magazine.cpp - 杂志的实现，含 ISSN 校验。
// 继承 BookBase，实现 ISSN 规则和 7 天借期。

#include "Magazine.h"

#include "TextUtil.h"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>

// 构造与析构。

Magazine::~Magazine() {
    // 调试用：加 -DLIB_SHOW_DTOR 编译时输出析构信息，可用于验证虚析构。
#ifdef LIB_SHOW_DTOR
    std::cout << "        · [析构] ~Magazine() 被调用 —— " << getTitle() << '\n';
#endif
}

Magazine::Magazine()
    : BookBase("", "未知杂志", "未知期刊社", 0)
    , m_year(0)
    , m_issue(0)
    , m_price(0.0)
{
}

Magazine::Magazine(const std::string& title,
                   const std::string& issn,
                   const std::string& publisher,
                   int                year,
                   int                issue,
                   double             price,
                   int                totalCount)
    : BookBase(issn, title, publisher, totalCount)
    , m_year(year < 0 ? 0 : year)
    , m_issue(issue < 0 ? 0 : issue)
    , m_price(price < 0 ? 0.0 : price)
{
}

// 以下函数实现基类的纯虚接口，override 让编译器检查签名是否匹配。

std::string Magazine::getTypeName() const {
    return "杂志";
}

std::string Magazine::getIdentifierLabel() const {
    return "ISSN";
}

bool Magazine::isIdentifierValid() const {
    return isValidIssn(getId());
}

int Magazine::getBorrowDays() const {
    return 7;  // 期刊周转快，借期短
}

std::string Magazine::getUnitName() const {
    return "册";
}

std::string Magazine::getBrief() const {
    std::ostringstream os;
    os << "[杂志] 《" << getTitle() << "》  " << getIssueLabel()
       << "  ￥" << std::fixed << std::setprecision(2) << m_price
       << "  ｜ 可借 " << getAvailableCount() << '/' << getTotalCount() << " 册";
    return os.str();
}

// 获取：各字段读取。

std::string Magazine::getIssueLabel() const {
    if (m_year <= 0 || m_issue <= 0) return "（期号未登记）";
    return std::to_string(m_year) + " 年第 " + std::to_string(m_issue) + " 期";
}

// 修改：校验失败不动原值。

bool Magazine::setYear(int year) {
    if (year < 1900 || year > 2100) return false;  // 年份兜底范围
    m_year = year;
    return true;
}

bool Magazine::setIssue(int issue) {
    if (issue <= 0) return false;
    m_issue = issue;
    return true;
}

bool Magazine::setPrice(double price) {
    if (price < 0) return false;
    m_price = price;
    return true;
}

// 校验 ISSN 格式。
bool Magazine::isValidIssn(const std::string& issn) {
    if (issn.empty()) return false;

    std::string digits;
    for (char c : issn) {
        if (c == '-') continue;  // 分隔符不计
        if (std::isdigit(static_cast<unsigned char>(c))) {
            digits.push_back(c);
        } else if (c == 'X' || c == 'x') {
            digits.push_back('X');  // 准许校验位 X，末位再校验
        } else {
            return false;
        }
    }

    if (digits.size() != 8) return false;  // ISSN 固定 8 位
    for (int i = 0; i < 7; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(digits[i]))) return false;
    }
    char last = digits[7];
    return std::isdigit(static_cast<unsigned char>(last)) || last == 'X';
}

void Magazine::printDetail() const {
    std::cout << "  ├─ 出版年："
              << (m_year > 0 ? std::to_string(m_year) + " 年" : std::string("（未登记）")) << '\n'
              << "  ├─ 期号  ："
              << (m_issue > 0 ? std::to_string(m_issue) + " 期" : std::string("（未登记）")) << '\n'
              << "  └─ 单价  ：￥" << std::fixed << std::setprecision(2) << m_price << '\n';
}

std::string Magazine::getTypeTag() const {
    return "MAG";
}

std::string Magazine::serializeDetail() const {
    std::ostringstream os;
    os << m_year << '|' << m_issue << '|'
       << std::fixed << std::setprecision(2) << m_price;
    return os.str();
}

bool Magazine::loadDetail(const std::vector<std::string>& fields, std::size_t from) {
    if (fields.size() < from + 3) return false;

    int    year  = 0;
    int    issue = 0;
    double price = 0.0;
    if (!text::toInt(fields[from],      year))  return false;
    if (!text::toInt(fields[from + 1],  issue)) return false;
    if (!text::toDouble(fields[from + 2], price)) return false;

    if (year < 0 || issue < 0 || price < 0) return false;

    m_year  = year;
    m_issue = issue;
    m_price = price;
    return true;
}