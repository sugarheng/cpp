#pragma once

#include <string>
#include <vector>

#include "BookBase.h"
#include "Reader.h"
#include "Date.h"

class Storage;

// 逾期清单中的一行，由 Library 汇总各读者的逾期条目得到。
struct OverdueItem {
    std::string readerId;       // 读者编号
    std::string readerName;     // 读者姓名
    std::string readerType;     // 学生 / 教师
    std::string resourceTitle;  // 资源名称
    std::string resourceId;     // 资源编号
    int         overdueDays;    // 逾期天数
    double      fine;           // 应缴罚款
};

// 分类统计中的一行，按资源类型聚合。
struct ResourceStat {
    std::string typeName;   // 资源类型名
    int         kinds;      // 种类数
    int         total;      // 总数量
    int         available;  // 可借数量
};

class Library;

// 首次运行时写入示例数据。
void seedDemoData(Library& library);

// 图书馆：系统的业务核心。
//
// 职责：
//   1. 持有全部馆藏与读者，管理它们的生命周期；
//   2. 提供增删改查、借还续借等对外接口；
//   3. 汇总统计、搜索、逾期报表；
//   4. 负责把整个状态写入文件，并在启动时读回。
//
// 与馆藏、读者是组合关系（持有指针并负责 delete）；
// 与 Storage、ResourceFactory 是依赖关系（只在存取时借用）。
//
// 容器用 vector<BookBase*> 而不是 vector<BookBase>：
// 后者会对象切片，派生类字段全部丢失，也无法混装四种不同大小的对象。
class Library {
public:
    Library();  // 建空库，日期取今天
    ~Library();                          // 释放全部馆藏与读者
    Library(const Library&)            = delete;
    Library& operator=(const Library&) = delete;  // 持有裸指针，禁止拷贝

    // 馆藏：增删改、调数量
    bool addResource(BookBase* resource);            // 接管所有权，编号重复则拒绝
    bool addCopies(const std::string& id, int n);  // 增加复本，采购用
    bool removeCopies(const std::string& id, int n);  // 减少复本，只能减在架部分
    bool removeResource(const std::string& id);  // 有外借时拒绝删除
    bool showResource(const std::string& id) const;  // 打印单个资源的完整信息
    void showAllResources() const;  // 逐条打印全部馆藏
    void showResourceList() const;  // 打印一览表，一行一种

    // 借还：只定位，规则在 Reader
    bool borrowResource(const std::string& readerId, const std::string& resourceId);  // 用系统日期借书
    bool borrowResource(const std::string& readerId, const std::string& resourceId,
                        const Date& today);  // 用指定日期借书
    bool returnResource(const std::string& readerId, const std::string& resourceId);  // 用系统日期还书
    bool returnResource(const std::string& readerId, const std::string& resourceId,
                        const Date& today);  // 用指定日期还书
    bool renewResource(const std::string& readerId, const std::string& resourceId);  // 续借一次，应还日顺延

    // 按编号查资源
    BookBase*       findById(const std::string& id);  // 查可修改的资源，找不到返回 nullptr
    const BookBase* findById(const std::string& id) const;  // 查只读资源，不能修改

    std::size_t getResourceCount() const { return m_resources.size(); }  // 得到馆藏种类数
    const std::vector<BookBase*>& getResources() const { return m_resources; }  // 拿到容器，只能看不能改

    // 读者：登记、注销
    bool addReader(Reader* reader);  // 接管读者对象，失败时负责释放
    bool removeReader(const std::string& id);  // 有未还或欠款则拒绝注销
    Reader*       findReaderById(const std::string& id);  // 查可修改的读者，找不到返回 nullptr
    const Reader* findReaderById(const std::string& id) const;  // 查只读读者，不能修改
    std::size_t getReaderCount() const { return m_readers.size(); }  // 得到读者人数
    const std::vector<Reader*>& getReaders() const { return m_readers; }  // 拿到容器，只能看不能改
    void showAllReaders() const;  // 逐个打印读者信息

    // 统计、搜索、逾期，都只读
    std::vector<ResourceStat>    getStatistics() const;  // 按类型汇总馆藏数量
    void                         showStatistics() const;  // 打印统计表
    std::vector<const BookBase*> search(const std::string& keyword) const;  // 按关键字匹配名称、编号、出版方
    std::vector<const BookBase*> filterByType(const std::string& typeName) const;  // 按类型名筛选资源
    std::vector<OverdueItem> getOverdueReport(const Date& today,
                                              double finePerDay = 0.5) const;  // 用指定日期生成，按逾期天数降序
    std::vector<OverdueItem> getOverdueReport(double finePerDay = 0.5) const;  // 用系统日期生成逾期清单
    void showReaderRecords(const std::string& readerId) const;  // 打印某个读者的记录
    void showAllRecords() const;  // 打印全馆记录

    // 存取：四个文件，坏行跳过
    bool loadAll(const Storage& storage);  // 启动时读回全部数据
    bool saveAll(const Storage& storage) const;  // 退出时写入全部数据

    const Date& getToday() const { return m_today; }  // 返回系统日期，逾期以此为准
    void setToday(const Date& today) { m_today = today; }  // 改日期，演示逾期用
    void print() const;  // 打印馆藏与读者数量

private:
    void clearAll();                   // 释放全部对象并清空容器

    std::vector<BookBase*> m_resources;  // 馆藏，多态持有
    std::vector<Reader*>   m_readers;    // 读者，多态持有
    Date                   m_today;      // 系统日期
};
