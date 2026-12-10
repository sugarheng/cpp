// VideoDisc.cpp - 音像光盘的实现，含 ISRC 校验。
// 继承 BookBase，实现 ISRC 规则和 3 天借期，且只对教师开放。

#include "VideoDisc.h"

#include "TextUtil.h"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>

// 构造与析构。

VideoDisc::~VideoDisc() {
    // 调试用：加 -DLIB_SHOW_DTOR 编译时输出析构信息，可用于验证虚析构。
#ifdef LIB_SHOW_DTOR
    std::cout << "        · [析构] ~VideoDisc() 被调用 —— " << getTitle() << '\n';
#endif
}

VideoDisc::VideoDisc()
    : BookBase("", "未知音像资料", "未知发行方", 0)
    , m_format("未知")
    , m_durationMin(0)
    , m_language("未知")
{
}

VideoDisc::VideoDisc(const std::string& title,
                     const std::string& isrc,
                     const std::string& publisher,
                     const std::string& format,
                     int                durationMin,
                     const std::string& language,
                     int                totalCount)
    : BookBase(isrc, title, publisher, totalCount)
    , m_format(format.empty() ? "未知" : format)
    , m_durationMin(durationMin < 0 ? 0 : durationMin)
    , m_language(language.empty() ? "未知" : language)
{
}

// 以下函数实现基类的纯虚接口，override 让编译器检查签名是否匹配。

std::string VideoDisc::getTypeName() const {
    return "音像光盘";
}

std::string VideoDisc::getIdentifierLabel() const {
    return "ISRC";
}

bool VideoDisc::isIdentifierValid() const {
    return isValidIsrc(getId());
}

int VideoDisc::getBorrowDays() const {
    return 3;
}

std::string VideoDisc::getUnitName() const {
    return "张";
}

std::string VideoDisc::getBrief() const {
    std::ostringstream os;
    os << "[音像光盘] 《" << getTitle() << "》  " << m_format;
    if (m_durationMin > 0) os << " · " << m_durationMin << " 分钟";
    os << "  ｜ 可借 " << getAvailableCount() << '/' << getTotalCount() << " 张";
    return os.str();
}

// 查询：各字段读取。

bool VideoDisc::isHighDefinition() const {
    std::string f;
    for (char c : m_format) f.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    return f == "BD" || f == "BLU-RAY" || f == "BLURAY";
}

// 修改：校验失败不动原值。

bool VideoDisc::setDiscFormat(const std::string& format) {
    if (format.empty()) return false;
    m_format = format;
    return true;
}

bool VideoDisc::setDurationMin(int durationMin) {
    if (durationMin <= 0) return false;
    m_durationMin = durationMin;
    return true;
}

bool VideoDisc::setLanguage(const std::string& language) {
    if (language.empty()) return false;
    m_language = language;
    return true;
}

// 校验 ISRC 格式。
bool VideoDisc::isValidIsrc(const std::string& isrc) {
    if (isrc.empty()) return false;

    std::string body;
    for (char c : isrc) {
        if (c == '-') continue;
        if (std::isalnum(static_cast<unsigned char>(c))) {
            body.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
        } else {
            return false;
        }
    }

    if (body.size() != 12) return false;  // ISRC 固定 12 位
    return std::isalpha(static_cast<unsigned char>(body[0])) &&
           std::isalpha(static_cast<unsigned char>(body[1]));  // 前两位是国家码
}

void VideoDisc::printDetail() const {
    std::cout << "  ├─ 载体格式：" << m_format
              << (isHighDefinition() ? "（高清载体）" : "") << '\n'
              << "  ├─ 时长    ："
              << (m_durationMin > 0 ? std::to_string(m_durationMin) + " 分钟"
                                    : std::string("（未登记）")) << '\n'
              << "  └─ 语种    ：" << m_language << '\n';
}

std::string VideoDisc::getTypeTag() const {
    return "VDISC";
}

std::string VideoDisc::serializeDetail() const {
    std::ostringstream os;
    os << text::cleanField(m_format) << '|'
       << m_durationMin << '|'
       << text::cleanField(m_language);
    return os.str();
}

bool VideoDisc::loadDetail(const std::vector<std::string>& fields, std::size_t from) {
    if (fields.size() < from + 3) return false;

    int duration = 0;
    if (!text::toInt(fields[from + 1], duration)) return false;
    if (fields[from].empty()) return false;
    if (duration < 0)         return false;

    m_format      = fields[from];
    m_durationMin = duration;
    m_language    = fields[from + 2];
    return true;
}
