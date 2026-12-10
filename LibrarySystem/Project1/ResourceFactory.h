#pragma once

#include <string>
#include <vector>

class BookBase;
class Reader;

// 对象工厂。
//
// 保存时靠多态：每类资源自己写 serializeDetail。
// 读取时问题不同，文件里只有字符串，必须由某个地方决定
// “标签 BOOK 该 new 出 Book”，这份知识无法回避，于是集中到这里。
//
// 全工程只有本类的实现需要 include 所有派生类；
// Library 和两个基类仍然只依赖抽象。
class ResourceFactory {
public:
    // 从一行文本重建资源对象。
    static BookBase* createResource(const std::string& line, std::string* error = nullptr);
    // 从一行文本重建读者对象。
    static Reader*   createReader(const std::string& line, std::string* error = nullptr);
};
