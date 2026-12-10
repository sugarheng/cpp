// Book.cpp - 一般图书的实现，含 ISBN 校验与特有字段输出。
// 继承 BookBase，实现 ISBN 规则和 30 天借期。

#include "Book.h"

#include "TextUtil.h"

#include <iostream>
#include <sstream>  // ostringstream（拼接 getBrief 的一行摘要）
#include <cctype>  // isdigit
#include <iomanip>  // setprecision

// 构造与析构：构造时调基类，析构可开关调试输出。

Book::~Book() {
    // 调试用：加 -DLIB_SHOW_DTOR 编译时输出析构信息，可用于验证虚析构。
#ifdef LIB_SHOW_DTOR
    std::cout << "        · [析构] ~Book() 被调用 —— " << getTitle() << '\n';
#endif
}

Book::Book()
    : BookBase("", "未知图书", "未知出版社", 0)
    , m_author("未知作者")
    , m_price(0.0)
    , m_pages(0)
{
}

// 初始化列表首项先调基类构造，顺序是“基类 → 成员 → 函数体”，
// 公共字段先就位，再填作者、价格、页数。
Book::Book(const std::string& title,
           const std::string& isbn,
           const std::string& publisher,
           const std::string& author,
           double             price,
           int                pages,
           int                totalCount)
    : BookBase(isbn, title, publisher, totalCount)
    , m_author(author.empty() ? "未知作者" : author)
    , m_price(price < 0 ? 0.0 : price)  // 价格不能为负
    , m_pages(pages < 0 ? 0 : pages)  // 页数不能为负
{
}

// 以下函数实现基类的纯虚接口，override 让编译器检查签名是否匹配。

std::string Book::getTypeName() const {
    return "一般图书";
}

std::string Book::getIdentifierLabel() const {
    return "ISBN";
}

bool Book::isIdentifierValid() const {
    return isValidIsbn(getId());
}

int Book::getBorrowDays() const {
    return 30;  // 图书借期最长：30 天
}

std::string Book::getUnitName() const {
    return "本";  // 覆盖基类默认的"件"
}

std::string Book::getBrief() const {
    std::ostringstream os;
    os << "[一般图书] 《" << getTitle() << "》  "
       << m_author << " 著  ￥" << std::fixed << std::setprecision(2) << m_price
       << "  ｜ 可借 " << getAvailableCount() << '/' << getTotalCount() << " 本";
    return os.str();
}

// 修改：校验失败不动原值。

bool Book::setAuthor(const std::string& author) {
    if (author.empty()) return false;
    m_author = author;
    return true;
}

bool Book::setPrice(double price) {
    if (price < 0) return false;
    m_price = price;
    return true;
}

bool Book::setPages(int pages) {
    if (pages <= 0) return false;
    m_pages = pages;
    return true;
}

// 校验 ISBN 格式。
// 去掉分隔符后必须是 10 位或 13 位，10 位末位可为 X。
bool Book::isValidIsbn(const std::string& isbn) {
    if (isbn.empty()) return false;

    std::string digits;
    for (char c : isbn) {
        if (c == '-') continue;  // 分隔符跳过
        if (std::isdigit(static_cast<unsigned char>(c))) {
            digits.push_back(c);
        } else if ((c == 'X' || c == 'x') && digits.size() == 9) {
            digits.push_back('X');  // 10 位 ISBN 的校验位
        } else {
            return false;  // 出现非法字符
        }
    }
    return digits.size() == 10 || digits.size() == 13;
}

void Book::printDetail() const {
    std::cout << "  ├─ 作者  ：" << m_author << '\n'
              << "  ├─ 价格  ：￥" << std::fixed << std::setprecision(2) << m_price << '\n'
              << "  └─ 页数  ：" << m_pages << " 页\n";
}

std::string Book::getTypeTag() const {
    return "BOOK";
}

std::string Book::serializeDetail() const {
    std::ostringstream os;
    os << text::cleanField(m_author) << '|'
       << std::fixed << std::setprecision(2) << m_price << '|'
       << m_pages;
    return os.str();
}

bool Book::loadDetail(const std::vector<std::string>& fields, std::size_t from) {
    if (fields.size() < from + 3) return false;

    double price = 0.0;
    int    pages = 0;
    if (!text::toDouble(fields[from + 1], price)) return false;
    if (!text::toInt(fields[from + 2], pages))    return false;

    // 逐项校验，全部通过才落地（失败原子性）。
    // 先存到临时变量，避免"改了一半失败"把对象弄成四不像。
    if (fields[from].empty()) return false;
    if (price < 0 || pages < 0) return false;

    m_author = fields[from];
    m_price  = price;
    m_pages  = pages;
    return true;
}
