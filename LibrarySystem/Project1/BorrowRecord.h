#pragma once

#include <string>
#include "Date.h"

// 借阅记录。
//
// 一条记录对应“谁借了什么、什么时候借、什么时候该还、还了没有”。
// 内嵌两个 Date（组合关系）：借出日与应还日。
// 记录本身不保存读者编号，写盘时由 Library 传入，归属关系由上层维护。
class BorrowRecord {
public:
    BorrowRecord();

    BorrowRecord(const std::string& resourceId,
                 const std::string& resourceTitle,
                 const Date&        borrowDate,
                 int                borrowDays = 30);

    // 读盘时使用：所有字段原样填入，不重新推算应还日，
    // 否则每读一次文件，历史记录的应还日都会被改成“今天 + 借期”。
    BorrowRecord(const std::string& resourceId,
                 const std::string& resourceTitle,
                 const Date&        borrowDate,
                 const Date&        dueDate,
                 bool               returned,
                 int                renewCount);

    std::string getResourceId()    const { return m_resourceId; }
    std::string getResourceTitle() const { return m_resourceTitle; }
    Date        getBorrowDate()    const { return m_borrowDate; }
    Date        getDueDate()       const { return m_dueDate; }
    bool        isReturned()       const { return m_returned; }
    int         getRenewCount()    const { return m_renewCount; }

    bool canRenew() const { return !m_returned && m_renewCount < 1; }  // 判断还能不能续借

    // 标记为已归还。
    void markReturned() { m_returned = true; }

    // 续借一次，应还日顺延。
    bool renewOnce(int days);

    // 判断这条记录是否逾期。
    bool   isOverdue(const Date& today) const;
    int    getOverdueDays(const Date& today) const;
    // 计算应缴罚款。
    double getFine(const Date& today, double finePerDay = 0.5) const;

    // 序列化为一行文本。
    std::string serialize(const std::string& readerId) const;
    // 从一行文本解析记录。
    static bool parse(const std::string& line, std::string& readerId, BorrowRecord& out);

    void print(const Date& today) const;  // 打印一条记录

private:
    std::string m_resourceId;     // 所借资源编号
    std::string m_resourceTitle;  // 所借资源名称，报表可直接使用
    Date        m_borrowDate;     // 组合：借出日期
    Date        m_dueDate;        // 组合：应还日期
    bool        m_returned;       // 是否已归还
    int         m_renewCount;     // 续借次数（0 或 1）
};
