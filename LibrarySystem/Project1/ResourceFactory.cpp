// ResourceFactory.cpp - 工厂实现：按类型标签创建资源与读者对象。
// 只有这里 include 全部派生类，Library 读盘时靠它重建对象。

#include "ResourceFactory.h"

#include "TextUtil.h"

// 只有工厂需要这些头文件
#include "Book.h"
#include "Magazine.h"
#include "EResource.h"
#include "VideoDisc.h"
#include "Student.h"
#include "Teacher.h"

#include <iostream>

// 内部小工具：失败时统一填错误信息
namespace {
    BookBase* fail(std::string* error, const std::string& reason) {
        if (error != nullptr) *error = reason;
        return nullptr;
    }

    Reader* failReader(std::string* error, const std::string& reason) {
        if (error != nullptr) *error = reason;
        return nullptr;
    }
}

// 从一行文本重建资源对象。
// 按标签创建具体类型，再填特有字段并恢复数量状态。
BookBase* ResourceFactory::createResource(const std::string& line, std::string* error) {
    const std::vector<std::string> f = text::split(line, '|');

    // 公共字段 8 项（含 offline），特有字段至少 1 项 → 下限 9
    if (f.size() < 9) {
        return fail(error, "字段数量不足（至少需要 9 项）");
    }

    int total = 0;
    int avail = 0;
    if (!text::toInt(f[4], total)) return fail(error, "馆藏总量不是整数：" + f[4]);
    if (!text::toInt(f[5], avail)) return fail(error, "可借数量不是整数：" + f[5]);
    if (total < 0 || avail < 0)    return fail(error, "数量不能为负数");
    if (avail > total)             return fail(error, "可借数量大于馆藏总量");

    const bool offline = (f[6] == "1");
    const std::string& tag = f[0];

    BookBase* resource = nullptr;

    // 文件里只有字符串，没法直接调派生类构造（参数各不相同），
    // 所以先按最小参数 new 出来，再用 loadDetail 填特有字段；
    // 填失败就把这个半成品 delete 掉。
    //
    // 分派：标签 → 具体类
    // 参数顺序各类型不同，但公共的前三项永远是 (title, id, publisher)。
    // 数量统一放最后一个参数（totalCount），与各派生类的签名一致。
    if (tag == "BOOK") {
        resource = new Book(f[2], f[1], f[3], "", 0.0, 0, total);
    } else if (tag == "MAG") {
        resource = new Magazine(f[2], f[1], f[3], 0, 0, 0.0, total);
    } else if (tag == "ERES") {
        resource = new EResource(f[2], f[1], f[3], "", 0.0, total, "");
    } else if (tag == "VDISC") {
        resource = new VideoDisc(f[2], f[1], f[3], "", 0, "", total);
    } else {
        return fail(error, "未知的资源类型标签：" + tag);
    }

    // 特有字段（虚函数，由对象自己解释）
    if (!resource->loadDetail(f, 7)) {
        delete resource;  // 半成品必须销毁，否则泄漏
        return fail(error, "特有字段格式不正确（" + tag + "）");
    }

    // 数量与状态
    resource->restoreFromStorage(total, avail, offline);
    return resource;
}

// 从一行文本重建读者对象。
Reader* ResourceFactory::createReader(const std::string& line, std::string* error) {
    const std::vector<std::string> f = text::split(line, '|');

    if (f.size() < 7) {
        return failReader(error, "字段数量不足（至少需要 7 项）");
    }

    int maxBorrow = 0;
    if (!text::toInt(f[4], maxBorrow)) return failReader(error, "借阅上限不是整数：" + f[4]);
    if (maxBorrow <= 0)                return failReader(error, "借阅上限必须为正数");

    double unpaidFine = 0.0;
    if (!text::toDouble(f[5], unpaidFine)) unpaidFine = 0.0;
    if (unpaidFine < 0)                    unpaidFine = 0.0;

    const std::string& tag = f[0];

    Reader* reader = nullptr;
    if (tag == "STUDENT") {
        // 年级先用空串，稍后由 loadDetail 填入
        reader = new Student(f[1], f[2], f[3], "", maxBorrow);
    } else if (tag == "TEACHER") {
        reader = new Teacher(f[1], f[2], f[3], "", maxBorrow);
    } else {
        return failReader(error, "未知的读者类型标签：" + tag);
    }

    if (!reader->loadDetail(f, 6)) {
        delete reader;
        return failReader(error, "特有字段格式不正确（" + tag + "）");
    }

    reader->setUnpaidFine(unpaidFine);
    return reader;
}
