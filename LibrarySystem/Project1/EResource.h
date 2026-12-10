#pragma once

#include "BookBase.h"

// 电子资源（期刊全文库、电子书等）。
//
// 与纸质资源的关键差异：
//   数量表示并发授权数，不是实体册数；“可借数为 0”意味着当前没有空余授权。
//   编号使用内部访问编号或 DOI；借期 15 天；单位为“份授权”。
//   特有字段是文件格式、文件大小、访问地址。
// 由于借还逻辑只依赖“可借数”，这套规则在电子资源上同样成立，不需要特殊处理。
class EResource : public BookBase {
public:
    EResource();
    EResource(const std::string& title,
              const std::string& accessNo,
              const std::string& provider,
              const std::string& format,
              double             sizeMB,
              int                licenseCount,
              const std::string& url);

    ~EResource() override;

    std::string getTypeName()        const override;
    std::string getIdentifierLabel() const override;
    bool        isIdentifierValid()  const override;
    int         getBorrowDays()      const override;
    std::string getUnitName()        const override;
    std::string getBrief()           const override;  // 份授权
    void        printDetail()        const override;

    // 存盘：ERES，格式|大小|URL。
    std::string getTypeTag()      const override;
    std::string serializeDetail() const override;  // 写特有字段
    bool        loadDetail(const std::vector<std::string>& fields,
                           std::size_t from) override;  // 读回特有字段

    // 读访问编号、格式、大小、地址。
    std::string getAccessNo() const { return getId(); }
    std::string getProvider() const { return getPublisher(); }
    std::string getFormat()   const { return m_format; }
    double      getSizeMB()   const { return m_sizeMB; }
    std::string getUrl()      const { return m_url; }

    bool isWebFormat() const;

    // 修改，校验失败不动原值。

    bool setFormat(const std::string& format);
    bool setUrl(const std::string& url);
    bool setSizeMB(double sizeMB);

    // 4~32 位字母、数字与 - _ . /。

    static bool isValidAccessNo(const std::string& accessNo);

private:
    std::string m_format;  // 文件格式
    double      m_sizeMB;  // 文件大小（MB）
    std::string m_url;     // 访问地址
};
