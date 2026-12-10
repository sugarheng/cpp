#pragma once

#include "Reader.h"

// 教师读者。
//
// 与学生的差异：
//   默认额度 10 种，且不受资源类型限制，可以借音像光盘。
// 特有数据是职称，存盘时由 serializeDetail 单独写出。
class Teacher : public Reader {
public:
    Teacher();
    Teacher(const std::string& teacherNo,
            const std::string& name,
            const std::string& department,
            const std::string& title,
            int                maxBorrow = 10);

    ~Teacher() override;

    std::string getReaderType() const override { return "教师"; }
    std::string getIdLabel()    const override { return "工号"; }
    std::string getTypeTag()    const override { return "TEACHER"; }

    // 判断教师能否借某种资源，一律放行，与学生的实现形成对照。
    bool canBorrowResource(const BookBase* resource) const override;

    void printDetail() const override;  // 补打职称

    std::string serializeDetail() const override;  // 写职称字段
    bool loadDetail(const std::vector<std::string>& fields, std::size_t from) override;  // 读回职称

    const std::string& getTitle() const { return m_title; }
    bool setTitle(const std::string& title);

private:
    std::string m_title;  // 职称：教授 / 副教授 / 讲师 / 助教
};
