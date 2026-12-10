#pragma once

#include "BookBase.h"

// 音像光盘。
//
// 与前三类资源相比差异最大：
//   编号用 ISRC（12 位，前两位是国家码）；载体格式、时长、语种是特有字段；
//   借期只有 3 天，周转最快；单位为“张”。
// 另外它重写了 isStudentForbidden，是“不同读者可借范围不同”这条规则的来源。
class VideoDisc : public BookBase {
public:
    VideoDisc();
    VideoDisc(const std::string& title,
              const std::string& isrc,
              const std::string& publisher,
              const std::string& format,
              int                durationMin,
              const std::string& language,
              int                totalCount = 1);

    ~VideoDisc() override;

    std::string getTypeName()        const override;
    std::string getIdentifierLabel() const override;
    bool        isIdentifierValid()  const override;
    int         getBorrowDays()      const override;
    std::string getUnitName()        const override;
    std::string getBrief()           const override;  // 张
    void        printDetail()        const override;

    bool isStudentForbidden() const override { return true; }

    // 存盘：VDISC，载体格式|时长|语种。
    std::string getTypeTag()      const override;
    std::string serializeDetail() const override;  // 写特有字段
    bool        loadDetail(const std::vector<std::string>& fields,
                           std::size_t from) override;  // 读回特有字段

    // 读 ISRC、载体格式、时长、语种。
    std::string getIsrc()        const { return getId(); }
    std::string getDiscFormat()  const { return m_format; }
    int         getDurationMin() const { return m_durationMin; }
    std::string getLanguage()    const { return m_language; }

    bool isHighDefinition() const;

    // 修改，校验失败不动原值。

    bool setDiscFormat(const std::string& format);
    bool setDurationMin(int durationMin);
    bool setLanguage(const std::string& language);

    // 去掉 '-' 后 12 位，前两位国家码。
    static bool isValidIsrc(const std::string& isrc);

private:
    std::string m_format;       // 载体格式（DVD / BD / CD）
    int         m_durationMin;  // 时长（分钟）
    std::string m_language;     // 语种
};
