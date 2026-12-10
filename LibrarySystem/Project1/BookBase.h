#pragma once

#include <string>
#include <vector>

// 资源状态。由可借数量推导，只有“下架”需要人工设置。
enum class ResourceStatus {
    AVAILABLE,      // 在馆可借
    BORROWED_OUT,   // 已全部借出
    OFFLINE         // 已下架 / 停订 / 停用
};

// 图书资源抽象基类。
//
// 职责：
//   1. 保存所有资源共有的数据（编号、名称、出版方、总量、可借数、状态）；
//   2. 用纯虚函数定义“每种资源必须回答的问题”，如类型名、编号规则、借期；
//   3. 提供与类型无关的公共操作，如借出一份、归还一份、增减复本；
//   4. 定义存盘协议：基类写公共字段，派生类写特有字段。
//
// 与派生类是 public 继承，四种资源通过 BookBase* 被 Library 统一管理；
// 与 Library 是组合关系（Library 持有指针集合并负责释放）。
class BookBase {
public:
    BookBase();
    BookBase(const std::string& id,
             const std::string& title,
             const std::string& publisher,
             int                totalCount);

    // 虚析构，释放派生类对象。
    virtual ~BookBase();

    // 子类必须回答的 6 个问题。
    virtual std::string getTypeName() const = 0;  // 返回资源类型名
    virtual std::string getIdentifierLabel() const = 0;  // 返回编号字段名
    virtual bool        isIdentifierValid() const = 0;  // 校验编号格式
    virtual int         getBorrowDays() const = 0;  // 返回借期天数
    virtual void        printDetail() const = 0;         // 输出本类型特有字段
    virtual std::string getBrief() const = 0;  // 返回一行摘要

    // 默认实现，子类不覆盖也能用。
    virtual bool        isStudentForbidden() const { return false; }  // 默认不限制，光盘覆盖
    virtual std::string getUnitName() const;  // 默认“件”，派生类覆盖
    virtual void        printInfo() const;  // 模板方法，先公共后特有

    // 存盘：基类写公共字段，派生类写特有字段。
    virtual std::string getTypeTag() const = 0;  // 返回存盘标签
    virtual std::string serializeDetail() const = 0;  // 写特有字段
    virtual bool loadDetail(const std::vector<std::string>& fields, std::size_t from) = 0;  // 读回特有字段
    std::string serialize() const;  // 拼成一行存盘
    void restoreFromStorage(int totalCount, int availableCount, bool offline);  // 读盘恢复数量与状态

    // 读编号、名称、数量、状态。
    std::string    getId()             const { return m_id; }
    std::string    getTitle()          const { return m_title; }
    std::string    getPublisher()      const { return m_publisher; }
    int            getTotalCount()     const { return m_totalCount; }
    int            getAvailableCount() const { return m_availableCount; }
    ResourceStatus getStatus()         const { return m_status; }
    std::string    getStatusText()     const;

    bool isAvailable() const {
        return m_status != ResourceStatus::OFFLINE && m_availableCount > 0;
    }

    // 修改，失败不动原值。
    bool setTitle(const std::string& title);
    bool setPublisher(const std::string& publisher);

    // 数量操作，规则与类型无关。
    bool borrowOne();            // 借出一份：可借数 -1
    bool returnOne();            // 归还一份：可借数 +1
    bool addCopies(int n);       // 增加复本：总量与可借数同步增加
    bool removeCopies(int n);    // 减少复本：只能减掉仍在架上的部分
    bool setOffline();           // 下架后不再外借，也不会被状态刷新改回

protected:
    // 按可借数量重新推导 AVAILABLE / BORROWED_OUT。
    void refreshStatus();

    std::string    m_id;              // 资源编号，全馆唯一
    std::string    m_title;           // 名称
    std::string    m_publisher;       // 出版 / 提供方
    int            m_totalCount;      // 馆藏总量（电子资源表示并发授权数）
    int            m_availableCount;  // 当前可借数量
    ResourceStatus m_status;          // 状态
};
