// Teacher.cpp - 教师读者的实现。
// 继承 Reader，只改额度和可借范围。

#include "Teacher.h"

#include "TextUtil.h"

#include <iostream>

Teacher::Teacher()
    : Reader("", "未知教师", "", 10)
    , m_title("")
{
}

Teacher::Teacher(const std::string& teacherNo,
                 const std::string& name,
                 const std::string& department,
                 const std::string& title,
                 int                maxBorrow)
    : Reader(teacherNo, name, department, maxBorrow)
    , m_title(title)
{
}

Teacher::~Teacher() {
}

// 判断教师能否借某种资源。
bool Teacher::canBorrowResource(const BookBase* /*resource*/) const {
    return true;
}

void Teacher::printDetail() const {
    std::cout << text::padTo("职称", 10) << "：" << (m_title.empty() ? "（未登记）" : m_title) << '\n';
}

std::string Teacher::serializeDetail() const {
    return text::cleanField(m_title);
}

bool Teacher::loadDetail(const std::vector<std::string>& fields, std::size_t from) {
    if (fields.size() < from + 1) return false;
    m_title = fields[from];
    return true;
}

bool Teacher::setTitle(const std::string& title) {
    if (title.empty()) return false;
    m_title = title;
    return true;
}
