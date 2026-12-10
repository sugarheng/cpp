#pragma once

#include "BookBase.h"

// 杂志（期刊）。
//
// 与一般图书的差异：
//   编号用 ISSN（8 位）；借期 7 天，因为期刊周转快；
//   数量单位为“册”；特有字段是出版年、期号、单价。
// 同一套接口在不同资源上给出不同答案，这正是多态要解决的问题。
class Magazine : public BookBase {
public:
    Magazine();
    Magazine(const std::string& title,
             const std::string& issn,
             const std::string& publisher,
             int                year,
             int                issue,
             double             price,
             int                totalCount = 1);

    ~Magazine() override;

    std::string getTypeName()        const override;
    std::string getIdentifierLabel() const override;
    bool        isIdentifierValid()  const override;
    int         getBorrowDays()      const override;
    std::string getUnitName()        const override;
    std::string getBrief()           const override;
    void        printDetail()        const override;

    // 存盘：MAG，出版年|期号|单价。
    std::string getTypeTag()      const override;
    std::string serializeDetail() const override;  // 写特有字段
    bool        loadDetail(const std::vector<std::string>& fields,
                           std::size_t from) override;  // 读回特有字段

    // 读 ISSN、年份、期号、单价。
    std::string getIssn()  const { return getId(); }
    int         getYear()  const { return m_year; }
    int         getIssue() const { return m_issue; }
    double      getPrice() const { return m_price; }

    std::string getIssueLabel() const;  // 如 "2026 年第 9 期"

    // 修改，校验失败不动原值。

    bool setYear(int year);
    bool setIssue(int issue);
    bool setPrice(double price);

    // 去掉 '-' 后 8 位。
    static bool isValidIssn(const std::string& issn);

private:
    int    m_year;   // 出版年份
    int    m_issue;  // 期号
    double m_price;  // 单册定价
};
