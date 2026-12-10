// EResource.cpp - 电子资源的实现，含访问编号校验。
// 继承 BookBase，实现访问编号规则和 15 天借期。

#include "EResource.h"

#include "TextUtil.h"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>

// 构造与析构。

EResource::~EResource() {
    // 调试用：加 -DLIB_SHOW_DTOR 编译时输出析构信息，可用于验证虚析构。
#ifdef LIB_SHOW_DTOR
    std::cout << "        · [析构] ~EResource() 被调用 —— " << getTitle() << '\n';
#endif
}

EResource::EResource()
    : BookBase("", "未知电子资源", "未知提供方", 0)
    , m_format("未知")
    , m_sizeMB(0.0)
    , m_url("")
{
}

EResource::EResource(const std::string& title,
                     const std::string& accessNo,
                     const std::string& provider,
                     const std::string& format,
                     double             sizeMB,
                     int                licenseCount,
                     const std::string& url)
    : BookBase(accessNo, title, provider, licenseCount)
    , m_format(format.empty() ? "未知" : format)
    , m_sizeMB(sizeMB < 0 ? 0.0 : sizeMB)
    , m_url(url)
{
}

// 以下函数实现基类的纯虚接口，override 让编译器检查签名是否匹配。

std::string EResource::getTypeName() const {
    return "电子资源";
}

std::string EResource::getIdentifierLabel() const {
    return "访问编号";
}

bool EResource::isIdentifierValid() const {
    return isValidAccessNo(getId());
}

int EResource::getBorrowDays() const {
    return 15;  // 介于图书与杂志之间
}

std::string EResource::getUnitName() const {
    return "份授权";  // 电子资源没有"本/册"，数量单位是并发授权
}

std::string EResource::getBrief() const {
    std::ostringstream os;
    os << "[电子资源] 《" << getTitle() << "》  " << m_format;
    if (m_sizeMB > 0) {
        os << " · " << std::fixed << std::setprecision(1) << m_sizeMB << " MB";
    }
    os << "  ｜ 可借 " << getAvailableCount() << '/' << getTotalCount() << " 份授权";
    return os.str();
}

// 查询：各字段读取。

// 判断是否为网页型资源。
bool EResource::isWebFormat() const {
    // 把格式转成大写再比较，避免 "html" / "HTML" 判成两种。
    std::string f;
    for (char c : m_format) f.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    return f == "HTML" || f == "HTM" || f == "ONLINE" || f == "WEB";
}

// 修改：校验失败不动原值。

bool EResource::setFormat(const std::string& format) {
    if (format.empty()) return false;
    m_format = format;
    return true;
}

bool EResource::setUrl(const std::string& url) {
    if (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0) return false;
    m_url = url;
    return true;
}

bool EResource::setSizeMB(double sizeMB) {
    if (sizeMB < 0) return false;
    m_sizeMB = sizeMB;
    return true;
}

// 校验访问编号格式。
bool EResource::isValidAccessNo(const std::string& accessNo) {
    if (accessNo.size() < 4 || accessNo.size() > 32) return false;

    bool hasAlnum = false;
    for (char c : accessNo) {
        unsigned char u = static_cast<unsigned char>(c);
        if (std::isalnum(u)) {
            hasAlnum = true;
        } else if (c != '-' && c != '_' && c != '.' && c != '/') {
            return false;  // 出现了白名单之外的字符
        }
    }
    return hasAlnum;
}

void EResource::printDetail() const {
    std::cout << "  ├─ 文件格式：" << m_format
              << (isWebFormat() ? "（网页型，可直接在线访问）" : "") << '\n'
              << "  ├─ 文件大小：";
    if (m_sizeMB > 0) {
        std::cout << std::fixed << std::setprecision(1) << m_sizeMB << " MB\n";
    } else {
        std::cout << "（未知）\n";
    }
    std::cout << "  └─ 访问地址：" << (m_url.empty() ? "（未登记）" : m_url) << '\n';
}

std::string EResource::getTypeTag() const {
    return "ERES";
}

std::string EResource::serializeDetail() const {
    std::ostringstream os;
    os << text::cleanField(m_format) << '|'
       << std::fixed << std::setprecision(1) << m_sizeMB << '|'
       << text::cleanField(m_url);
    return os.str();
}

bool EResource::loadDetail(const std::vector<std::string>& fields, std::size_t from) {
    if (fields.size() < from + 3) return false;

    double sizeMB = 0.0;
    if (!text::toDouble(fields[from + 1], sizeMB)) return false;
    if (fields[from].empty()) return false;  // 格式不能为空
    if (sizeMB < 0)           return false;

    m_format = fields[from];
    m_sizeMB = sizeMB;
    m_url    = fields[from + 2];
    return true;
}
