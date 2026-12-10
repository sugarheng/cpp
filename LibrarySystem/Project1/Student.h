#pragma once

#include "Reader.h"

// 学生读者。
//
// 与教师的差异体现在两处真实行为上，而不是只有名称不同：
//   1. 默认借阅额度 5 种（教师 10 种）；
//   2. 不能借音像光盘。
// 特有数据是年级，存盘时由 serializeDetail 单独写出。
class Student : public Reader {
public:
    Student();
    Student(const std::string& studentNo,
            const std::string& name,
            const std::string& department,
            const std::string& grade,
            int                maxBorrow = 5);

    // 析构学生对象，由基类虚析构间接触发。
    ~Student() override;

    std::string getReaderType() const override { return "学生"; }
    std::string getIdLabel()    const override { return "学号"; }
    std::string getTypeTag()    const override { return "STUDENT"; }

    // 判断学生能否借某种资源。
    bool canBorrowResource(const BookBase* resource) const override;

    void printDetail() const override;  // 补打年级

    std::string serializeDetail() const override;  // 写年级字段
    bool loadDetail(const std::vector<std::string>& fields, std::size_t from) override;  // 读回年级

    const std::string& getGrade() const { return m_grade; }
    bool setGrade(const std::string& grade);

private:
    std::string m_grade;  // 年级，如 “2025级”
};
