#pragma once

#include <string>
#include <vector>

// 文本工具。
//
// 这些函数没有状态，也不属于某个业务对象，所以放在 namespace 里，
// 而不是硬包成一个类。
namespace text {

// 清洗写盘前的字段。
std::string cleanField(const std::string& s);

// 按分隔符切分字符串。
std::vector<std::string> split(const std::string& line, char sep);

// 把字符串转成整数。
bool toInt(const std::string& s, int& out);
// 把字符串转成浮点数。
bool toDouble(const std::string& s, double& out);

// 去掉首尾空白。
std::string trim(const std::string& s);
// 转成小写，用于忽略大小写的搜索。
std::string toLower(const std::string& s);

// 计算字符串在终端上的显示宽度。
int displayWidth(const std::string& s);

// 按显示宽度右侧补空格。
std::string padTo(const std::string& s, int width);

// 按显示宽度截断字符串。
std::string clipTo(const std::string& s, int width);

// 格式化金额，如 ￥12.50。
std::string money(double value);

}  // namespace text
