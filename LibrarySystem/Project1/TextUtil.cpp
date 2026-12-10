// TextUtil.cpp - 文本工具实现。
// 无状态工具，各层都能用。

#include "TextUtil.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace text {

// 清洗与切分：写盘前清字段，按分隔符拆。

// 把分隔符 | 与换行替换成空格，保证一条记录只占一行、字段数不变。
std::string cleanField(const std::string& s) {
    std::string r;
    r.reserve(s.size());
    for (char c : s) {
        if (c == '|' || c == '\n' || c == '\r') {
            r.push_back(' ');
        } else {
            r.push_back(c);
        }
    }
    return r;
}

// 手写循环而不用 getline，是为了保留空字段：
// 连续分隔符之间、末尾分隔符之后都要切出空串，否则字段会错位。
std::vector<std::string> split(const std::string& line, char sep) {
    std::vector<std::string> parts;
    std::string current;

    for (char c : line) {
        if (c == sep) {
            parts.push_back(current);
            current.clear();
        } else if (c != '\r') {  // Windows 换行残留的 \r 直接丢掉
            current.push_back(c);
        }
    }
    parts.push_back(current);  // 收尾：最后一个分隔符之后的内容
    return parts;
}

// 数值转换：字符串转 int / double。

bool toInt(const std::string& s, int& out) {
    const std::string t = trim(s);
    if (t.empty()) return false;

    char* end = nullptr;
    const long value = std::strtol(t.c_str(), &end, 10);
    if (end == t.c_str() || *end != '\0') return false;  // 有非数字字符 → 整串都算失败
    if (value < -2147483647L || value > 2147483647L) return false;

    out = static_cast<int>(value);
    return true;
}

// 失败不改 out。
bool toDouble(const std::string& s, double& out) {
    const std::string t = trim(s);
    if (t.empty()) return false;

    char* end = nullptr;
    const double value = std::strtod(t.c_str(), &end);
    if (end == t.c_str() || *end != '\0') return false;

    out = value;
    return true;
}

// 空白与大小写：去首尾空白、转小写。

std::string trim(const std::string& s) {
    std::size_t begin = 0;
    std::size_t end   = s.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(s[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(begin, end - begin);
}

std::string toLower(const std::string& s) {
    std::string r;
    r.reserve(s.size());
    for (char c : s) {
        r.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return r;
}

// 排版：中文宽度、补白、截断、金额。

// UTF-8 变长编码：中文 3 字节、显示宽度 2，不能按字节算列宽。
int displayWidth(const std::string& s) {
    int w = 0;
    for (std::size_t i = 0; i < s.size(); ) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80)              { w += 1; i += 1; }  // ASCII
        else if ((c >> 5) == 0x6)  { w += 1; i += 2; }  // 2 字节
        else if ((c >> 4) == 0xE)  { w += 2; i += 3; }  // 3 字节（中文）
        else if ((c >> 3) == 0x1E) { w += 2; i += 4; }  // 4 字节
        else                       { w += 1; i += 1; }  // 非法字节，按 1 列处理，保证不死循环
    }
    return w;
}

// 不能用 setw，它按字节算会错位。
std::string padTo(const std::string& s, int width) {
    const int w = displayWidth(s);
    std::string r = s;
    if (w < width) r.append(static_cast<std::size_t>(width - w), ' ');
    return r;
}

// 按 UTF-8 边界切，别切半个汉字。
std::string clipTo(const std::string& s, int width) {
    if (width <= 1 || displayWidth(s) <= width) return s;

    std::string out;
    int w = 0;
    for (std::size_t i = 0; i < s.size(); ) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        std::size_t len = 1;
        int cw = 1;
        if (c < 0x80)              { len = 1; cw = 1; }
        else if ((c >> 5) == 0x6)  { len = 2; cw = 1; }
        else if ((c >> 4) == 0xE)  { len = 3; cw = 2; }
        else if ((c >> 3) == 0x1E) { len = 4; cw = 2; }

        if (w + cw > width - 1) break;  // 留 1 列给省略号
        out.append(s, i, len);
        w += cw;
        i += len;
    }
    out += "…";  // UTF-8 省略号，宽度按 2 计
    return out;
}

std::string money(double value) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "￥%.2f", value);
    return std::string(buf);
}

}  // namespace text
