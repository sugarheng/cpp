// Storage.cpp - 文件存储实现，封装 fstream 的读写与安全替换。
// 被 Library 和 UserManager 借用，只管文件读写。

#include "Storage.h"

#include <cstdio>  // std::remove / std::rename
#include <fstream>
#include <sys/stat.h>  // stat：判断目录是否存在

#ifdef _WIN32
#include <direct.h>  // _mkdir
#else
#include <unistd.h>
#endif

// 构造与目录：目录不存在就建。

Storage::Storage(const std::string& dir)
    : m_dir(dir.empty() ? std::string("data") : dir)
{
}

// 目录不在就创建；已存在时要确认它确实是目录。
bool Storage::ensureDir() const {
    struct stat info;
    if (stat(m_dir.c_str(), &info) == 0) {
        return (info.st_mode & S_IFDIR) != 0;  // 存在且确实是目录
    }
#ifdef _WIN32
    return _mkdir(m_dir.c_str()) == 0;
#else
    return mkdir(m_dir.c_str(), 0755) == 0;
#endif
}

// 目录加文件名，统一用正斜杠，Windows 也认。
std::string Storage::path(const std::string& fileName) const {
    // 简单拼接即可：本工程的文件名都是纯英文，不含空格与特殊字符。
    if (m_dir.empty()) return fileName;
    if (m_dir.back() == '/' || m_dir.back() == '\\') return m_dir + fileName;
    return m_dir + "/" + fileName;  // 正斜杠在 Windows 上同样有效
}

// 能打开就算存在。
bool Storage::exists(const std::string& fileName) const {
    std::ifstream in(path(fileName).c_str(), std::ios::binary);
    return in.good();
}

// 逐行读，去 \r，跳过空行和注释。
bool Storage::readLines(const std::string& fileName, std::vector<std::string>& out) const {
    out.clear();

    std::ifstream in(path(fileName).c_str(), std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        return false;  // 文件不存在 / 没有读权限
    }

    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // 空行和 # 注释行跳过，数据文件里可以写说明。
        if (line.empty() || line[0] == '#') continue;
        out.push_back(line);
    }

    return true;
}

// 原子写入：先写 .tmp，成功后再替换正式文件。
bool Storage::writeLines(const std::string& fileName, const std::vector<std::string>& lines) const {
    if (!ensureDir()) {
        return false;
    }

    const std::string target = path(fileName);
    const std::string temp   = target + ".tmp";

    // 先写 .tmp，写成功再替换。
    std::ofstream out(temp.c_str(), std::ios::out | std::ios::trunc | std::ios::binary);
    if (!out.is_open()) {
        return false;
    }

    for (const std::string& line : lines) {
        out << line << "\r\n";  // 显式写 CRLF：Windows 记事本打开不会挤成一行
    }

    out.flush();  // 先把缓冲区刷到磁盘
    if (!out.good()) {  // 磁盘满 / 权限不足
        out.close();
        std::remove(temp.c_str());
        return false;
    }
    out.close();  // 必须关闭：Windows 上文件被占用时 rename 会失败

    // 断电或磁盘满时，旧文件仍然完好。
    // 旧文件先改名 .bak，再把 .tmp 改成正式名；失败就改回去。
    // 直接 remove 再 rename 的话，中间失败旧数据就没了。
    const std::string backup = target + ".bak";
    std::remove(backup.c_str());
    std::rename(target.c_str(), backup.c_str());  // 没有旧文件时失败，忽略即可

    if (std::rename(temp.c_str(), target.c_str()) != 0) {
        std::rename(backup.c_str(), target.c_str());  // 回滚
        std::remove(temp.c_str());
        return false;
    }

    std::remove(backup.c_str());  // 成功：删掉备份
    return true;
}
