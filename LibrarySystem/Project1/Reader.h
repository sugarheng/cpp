#pragma once

#include <string>
#include <vector>

#include "BookBase.h"
#include "BorrowRecord.h"
#include "Date.h"

// 借阅人抽象基类。
//
// 职责：
//   1. 保存读者基本信息与借阅额度；
//   2. 持有本人的借阅记录（组合关系，记录随读者生灭）；
//   3. 实现借书、还书、续借的完整规则；
//   4. 统计本人逾期条目与未缴罚款。
//
// 与资源的关系是依赖：borrowBook 接收 BookBase*，只通过指针修改资源状态，
// 不拥有资源，也不关心它具体是图书、杂志还是光盘。
// 与 Library 的关系是组合：Library 持有 Reader* 并负责释放。
class Reader {
public:
    Reader();
    Reader(const std::string& id,
           const std::string& name,
           const std::string& department,
           int                maxBorrow);

    // 虚析构，释放派生类读者对象。
    virtual ~Reader();

    // 子类必须回答的问题。
    virtual std::string getReaderType() const = 0;  // 返回类型名：学生 / 教师
    virtual std::string getIdLabel()    const = 0;  // 返回编号名：学号 / 工号
    virtual std::string getTypeTag()    const = 0;  // 返回存盘标签

    // 判断该读者能否借这种资源，规则由派生类回答。
    virtual bool canBorrowResource(const BookBase* resource) const = 0;

    // 存盘：派生类补年级 / 职称。
    virtual std::string serializeDetail() const = 0;
    virtual bool loadDetail(const std::vector<std::string>& fields,
                            std::size_t from) = 0;  // 读回年级 / 职称
    std::string serialize() const;  // 拼成一行存盘

    // 读编号、姓名、院系、额度、欠款。
    const std::string& getId()         const { return m_id; }
    const std::string& getName()       const { return m_name; }
    const std::string& getDepartment() const { return m_department; }
    int                getMaxBorrow()  const { return m_maxBorrow; }
    double             getUnpaidFine() const { return m_unpaidFine; }

    // 算额度、查记录，已借数由记录统计。
    int  getBorrowedCount() const;
    int  getRemainingQuota() const { return m_maxBorrow - getBorrowedCount(); }
    bool canBorrowMore() const { return getBorrowedCount() < m_maxBorrow; }  // 判断还有没有额度

    bool hasBorrowedResource(const std::string& resourceId) const;  // 判断是否正持有该资源
    const std::vector<BorrowRecord>& getRecords() const { return m_records; }

    bool setName(const std::string& name);
    bool setDepartment(const std::string& department);
    bool setMaxBorrow(int maxBorrow);

    // 借还：规则在这里，Library 只定位。
    // 办理借书：检查权限与额度，生成一条借阅记录，并把资源借出数减一。
    bool borrowBook(BookBase* resource, const Date& today);
    // 办理还书：结算逾期罚款，标记记录已归还，资源可借数加一。
    bool returnBook(BookBase* resource, const Date& today);
    // 办理续借：应还日顺延一个借期。
    bool renewBook(BookBase* resource, const Date& today);

    // 列逾期条目、收罚款，已还的不算逾期。
    // 本人当前所有逾期条目，供 Library 汇总成全馆报表。
    struct OverdueInfo {
        std::string resourceId;     // 资源编号
        std::string resourceTitle;  // 资源名称
        int         overdueDays;    // 逾期天数
        double      fine;
    };  // 应缴罚款
    std::vector<OverdueInfo> getOverdueInfos(const Date& today,
                                             double finePerDay = 0.5) const;

    void addFine(double amount) { if (amount > 0) m_unpaidFine += amount; }  // 累加欠款
    // 缴清全部欠款。
    bool payFine(double& paid);

    // 读盘时恢复记录与欠款。
    void addRecord(const BorrowRecord& record) { m_records.push_back(record); }
    void setUnpaidFine(double fine) { m_unpaidFine = (fine > 0 ? fine : 0.0); }

    // 打印摘要、详情与记录。
    virtual void print() const;
    virtual void printDetail() const;  // 派生类补打特有字段
    void printRecords(const Date& today) const;  // 打印本人的借阅记录

protected:
    // 查找未归还且编号匹配的记录下标，找不到返回 -1。
    int findActiveRecord(const std::string& resourceId) const;

    std::string m_id;
    std::string m_name;
    std::string m_department;
    int         m_maxBorrow;     // 最多可同时借几种资源
    double      m_unpaidFine;
    std::vector<BorrowRecord> m_records;  // 未缴罚款累计
};
