// Student.cpp - 学生读者的实现。
// 继承 Reader，只改额度和可借范围。

#include "Student.h"

#include "TextUtil.h"

#include <iostream>

Student::Student()
    : Reader("", "未知学生", "", 5)  // 初始化列表首项调基类构造（固定写法）
    , m_grade("")
{
}

Student::Student(const std::string& studentNo,
                 const std::string& name,
                 const std::string& department,
                 const std::string& grade,
                 int                maxBorrow)
    : Reader(studentNo, name, department, maxBorrow)
    , m_grade(grade)
{
}

Student::~Student() {
}

// 判断学生能否借某种资源。
// 询问资源的 isStudentForbidden，不写死资源类型。
bool Student::canBorrowResource(const BookBase* resource) const {
    if (resource == nullptr) return false;
    return !resource->isStudentForbidden();
}

void Student::printDetail() const {
    std::cout << text::padTo("年级", 10) << "：" << (m_grade.empty() ? "（未登记）" : m_grade) << '\n';
}

std::string Student::serializeDetail() const {
    return text::cleanField(m_grade);
}

bool Student::loadDetail(const std::vector<std::string>& fields, std::size_t from) {
    if (fields.size() < from + 1) return false;
    m_grade = fields[from];
    return true;
}

bool Student::setGrade(const std::string& grade) {
    if (grade.empty()) return false;
    m_grade = grade;
    return true;
}
