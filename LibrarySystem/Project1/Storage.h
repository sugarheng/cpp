#pragma once

#include <string>
#include <vector>

// 文件存储层。
//
// 把 fstream 的细节封装起来，上层只需要说“把这个文件读成一组行”
// 或“把这一组行写进这个文件”，不必关心打开模式、换行符、路径分隔符。
//
// 与 Library、UserManager 是依赖关系：它们通过参数借用 Storage，
// Storage 的生命周期由 main 管理。
class Storage {
public:
    // 指定数据目录构造，默认 "data"（相对当前工作目录）。
    explicit Storage(const std::string& dir = "data");

    bool ensureDir() const;  // 目录不存在就创建
    std::string path(const std::string& fileName) const;  // 拼出完整路径
    bool exists(const std::string& fileName) const;  // 判断文件是否存在

    // 把文件读成一组行。
    bool readLines(const std::string& fileName, std::vector<std::string>& out) const;

    // 把一组行原子写入文件。
    bool writeLines(const std::string& fileName, const std::vector<std::string>& lines) const;

    const std::string& getDir() const { return m_dir; }

private:
    std::string m_dir;
};
