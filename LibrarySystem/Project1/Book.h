#pragma once

#include "BookBase.h"

// 一般图书。
//
// 与基类的差异：
//   编号使用 ISBN（10 或 13 位）；借期 30 天，在四类资源中最长；
//   数量单位为“本”；除公共字段外还有作者、价格、页数。
// 它是 Library 馆藏中出现最多的一类，其余三类资源的接口与它完全一致。
class Book : public BookBase {
public:
    Book();
    Book(const std::string& title,
         const std::string& isbn,
         const std::string& publisher,
         const std::string& author,
         double             price,
         int                pages,
         int                totalCount = 1);

    ~Book() override;

    // 基类六个纯虚函数的图书版实现
    std::string getTypeName()        const override;
    std::string getIdentifierLabel() const override;
    bool        isIdentifierValid()  const override;
    int         getBorrowDays()      const override;
    std::string getUnitName()        const override;
    std::string getBrief()           const override;
    void        printDetail()        const override;

    // 存盘：BOOK，作者|价格|页数。
    std::string getTypeTag()      const override;
    std::string serializeDetail() const override;  // 写特有字段
    bool        loadDetail(const std::vector<std::string>& fields,
                           std::size_t from) override;  // 读回特有字段

    // 读编号、作者、价格、页数。
    std::string getIsbn()   const { return getId(); }
    std::string getAuthor() const { return m_author; }
    double      getPrice()  const { return m_price; }
    int         getPages()  const { return m_pages; }

    // 修改，校验失败不动原值。

    bool setAuthor(const std::string& author);
    bool setPrice(double price);
    bool setPages(int pages);

    // 去掉 '-' 后 10 或 13 位。
    static bool isValidIsbn(const std::string& isbn);

private:
    std::string m_author;  // 作者
    double      m_price;   // 价格（元）
    int         m_pages;   // 页数
};
