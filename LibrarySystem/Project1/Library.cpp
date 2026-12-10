// Library.cpp - 图书馆实现：馆藏与读者管理、借还、统计、数据存取。
// 被 ConsoleUI 调用；自己持有 BookBase* 和 Reader*，存取时借用 Storage。

#include "Library.h"

#include "Storage.h"
#include "ResourceFactory.h"
#include "TextUtil.h"

#include <algorithm>  // std::sort
#include <iostream>
#include <iomanip>
#include <sstream>

// 数据文件名集中定义，改路径只改这一处。
namespace {
    const char* kResourceFile = "resources.dat";
    const char* kReaderFile   = "readers.dat";
    const char* kRecordFile   = "records.dat";
    const char* kMetaFile     = "meta.dat";

    const char* kResourceHeader =
        "# LibrarySystem resources v1  (TYPE|id|title|publisher|total|available|offline|detail...)";
    const char* kReaderHeader =
        "# LibrarySystem readers v1  (TYPE|id|name|department|maxBorrow|unpaidFine|detail)";
    const char* kRecordHeader =
        "# LibrarySystem records v1  (readerId|resourceId|resourceTitle|borrowDate|dueDate|returned|renewCount)";

    // 小技巧：临时"关掉" cout
    // 初始化示例数据时会调用 addResource / borrowBook，它们本应打印提示。
    // 这里临时把 cout 的缓冲区换成字符串流，避免首次运行前刷出大量日志，
    // 作用域结束时自动换回标准输出。
    class ScopedSilence {
    public:
        ScopedSilence() : m_old(std::cout.rdbuf(m_sink.rdbuf())) {}
        ~ScopedSilence() { std::cout.rdbuf(m_old); }
    private:
        std::ostringstream m_sink;
        std::streambuf*    m_old;
    };
}

// 构造与析构：建空库，退出时释放全部对象。

Library::Library()
    : m_today(Date::today())  // 默认用本机日期，之后可由管理员调整
{
}

Library::~Library() {
    clearAll();
}

// 释放全部对象再清空容器。
void Library::clearAll() {
    for (BookBase* r : m_resources) {
        delete r;
    }
    m_resources.clear();

    for (Reader* r : m_readers) {
        delete r;
    }
    m_readers.clear();
}

// 馆藏管理：增删改、调复本，删除前查外借。

// 接管所有权；编号重复时拒绝并释放。
bool Library::addResource(BookBase* resource) {
    if (resource == nullptr) {
        std::cout << "  [失败] 资源指针为空，无法入库。\n";
        return false;
    }

    // 同一编号应加复本，调 addCopies。
    if (findById(resource->getId()) != nullptr) {
        std::cout << "  [失败] 编号 " << resource->getId()
                  << " 已存在，请改用\"增加数量\"功能。\n";
        delete resource;
        return false;
    }

    // 编号格式由虚函数校验，四类资源各按各的规则。
    if (!resource->isIdentifierValid()) {
        std::cout << "  [提示] 编号 " << resource->getId() << " 不符合 "
                  << resource->getIdentifierLabel()
                  << " 的格式规范，仍予入库，请人工复核。\n";
    }

    m_resources.push_back(resource);

    std::cout << "  [入库] " << resource->getTypeName() << "《" << resource->getTitle()
              << "》×" << resource->getTotalCount() << ' '
              << resource->getUnitName() << "（编号 " << resource->getId() << "）\n";
    return true;
}

// 按编号找，没有返回 nullptr。
BookBase* Library::findById(const std::string& id) {
    for (BookBase* r : m_resources) {
        if (r != nullptr && r->getId() == id) {
            return r;  // 返回真对象地址，改它才有效
        }
    }
    return nullptr;
}

// 只读版本，返回 const 指针。
const BookBase* Library::findById(const std::string& id) const {
    for (const BookBase* r : m_resources) {
        if (r != nullptr && r->getId() == id) {
            return r;
        }
    }
    return nullptr;
}

// 补货，转基类的数量操作。
bool Library::addCopies(const std::string& id, int n) {
    BookBase* res = findById(id);
    if (res == nullptr) {
        std::cout << "  [失败] 未找到资源：" << id << '\n';
        return false;
    }

    const int before = res->getTotalCount();
    if (!res->addCopies(n)) {
        std::cout << "  [失败] 增加数量被拒绝（数量需为正数，且资源不能处于下架状态）。\n";
        return false;
    }

    std::cout << "  [增补] 《" << res->getTitle() << "》数量 "
              << before << " → " << res->getTotalCount()
              << ' ' << res->getUnitName()
              << "（可借 " << res->getAvailableCount() << "）\n";
    return true;
}

// 只能减在架部分，借出的等归还。
bool Library::removeCopies(const std::string& id, int n) {
    BookBase* res = findById(id);
    if (res == nullptr) {
        std::cout << "  [失败] 未找到资源：" << id << '\n';
        return false;
    }

    const int beforeTotal = res->getTotalCount();
    const int beforeAvail = res->getAvailableCount();

    if (!res->removeCopies(n)) {
        std::cout << "  [失败] 减少数量被拒绝：最多只能减掉\"还在架上\"的 "
                  << beforeAvail << ' ' << res->getUnitName()
                  << "（已借出的部分要等归还）。\n";
        return false;
    }

    std::cout << "  [减量] 《" << res->getTitle() << "》数量 "
              << beforeTotal << " → " << res->getTotalCount()
              << ' ' << res->getUnitName()
              << "（可借 " << res->getAvailableCount() << "）\n";
    return true;
}

// 走虚函数，输出内容随真实类型变。
bool Library::showResource(const std::string& id) const {
    const BookBase* res = findById(id);
    if (res == nullptr) {
        std::cout << "  [失败] 未找到资源：" << id << '\n';
        return false;
    }
    res->printInfo();  // 同一个调用，四种资源打出四套内容
    return true;
}

// 逐条打印，每条走自己的 printInfo。
void Library::showAllResources() const {
    if (m_resources.empty()) {
        std::cout << "  （馆藏为空）\n";
        return;
    }

    std::cout << "全馆资源共 " << m_resources.size() << " 种：\n";
    for (std::size_t i = 0; i < m_resources.size(); ++i) {
        std::cout << "\n[" << (i + 1) << "] ";
        m_resources[i]->printInfo();  // 多态：循环体不知道有几类资源
    }
}

// 一行一种，内容由 getBrief 生成。
void Library::showResourceList() const {
    if (m_resources.empty()) {
        std::cout << "  （馆藏为空）\n";
        return;
    }

    std::cout << "  全馆资源一览（共 " << m_resources.size() << " 种）：\n";
    for (std::size_t i = 0; i < m_resources.size(); ++i) {
        if (m_resources[i] == nullptr) continue;
        std::cout << "   " << text::padTo(std::to_string(i + 1) + ".", 5)
                  << m_resources[i]->getBrief() << '\n';
    }
}

// 有未还记录时拒绝删除。
bool Library::removeResource(const std::string& id) {
    for (std::vector<BookBase*>::iterator it = m_resources.begin();
         it != m_resources.end(); ++it) {
        BookBase* res = *it;
        if (res == nullptr || res->getId() != id) continue;

        if (res->getAvailableCount() < res->getTotalCount()) {
            std::cout << "  [失败] 《" << res->getTitle() << "》还有 "
                      << (res->getTotalCount() - res->getAvailableCount())
                      << ' ' << res->getUnitName() << "在外借中，不能删除。\n";
            return false;
        }

        std::cout << "  [删除] " << res->getTypeName() << "《" << res->getTitle()
                  << "》（编号 " << res->getId() << "）\n";

        // 先 delete 再 erase，erase 返回下一个迭代器。
        delete res;  // 释放对象（依赖虚析构）
        m_resources.erase(it);  // 从容器中摘除（后面的元素自动前移）
        return true;
    }

    std::cout << "  [失败] 未找到资源：" << id << '\n';
    return false;
}

// 借还：定位读者与资源，规则交给 Reader。

// 系统日期借书，转带日期的重载。
bool Library::borrowResource(const std::string& readerId, const std::string& resourceId) {
    return borrowResource(readerId, resourceId, m_today);
}

// 借书：定位双方，规则交给 Reader。
bool Library::borrowResource(const std::string& readerId, const std::string& resourceId,
                             const Date& today) {
    std::cout << "\n>> 借阅请求：读者[" << readerId << "] 借 资源[" << resourceId << "]\n";

    Reader* reader = findReaderById(readerId);
    if (reader == nullptr) {
        std::cout << "  [失败] 未找到该读者：" << readerId << '\n';
        return false;
    }

    BookBase* res = findById(resourceId);  // 基类指针，指向任意派生类资源
    if (res == nullptr) {
        std::cout << "  [失败] 馆藏中没有该资源：" << resourceId << '\n';
        return false;
    }

    return reader->borrowBook(res, today);  // 动态绑定：学生/教师各按各的规则
}

// 系统日期还书。
bool Library::returnResource(const std::string& readerId, const std::string& resourceId) {
    return returnResource(readerId, resourceId, m_today);
}

// 先结算罚款，再恢复库存。
bool Library::returnResource(const std::string& readerId, const std::string& resourceId,
                             const Date& today) {
    std::cout << "\n>> 归还请求：读者[" << readerId << "] 还 资源[" << resourceId << "]\n";

    Reader* reader = findReaderById(readerId);
    if (reader == nullptr) {
        std::cout << "  [失败] 未找到该读者：" << readerId << '\n';
        return false;
    }

    BookBase* res = findById(resourceId);
    if (res == nullptr) {
        std::cout << "  [失败] 馆藏中没有该资源：" << resourceId << '\n';
        return false;
    }

    return reader->returnBook(res, today);
}

// 续借一次，应还日顺延一个借期。
bool Library::renewResource(const std::string& readerId, const std::string& resourceId) {
    std::cout << "\n>> 续借请求：读者[" << readerId << "] 续 资源[" << resourceId << "]\n";

    Reader* reader = findReaderById(readerId);
    if (reader == nullptr) {
        std::cout << "  [失败] 未找到该读者：" << readerId << '\n';
        return false;
    }

    BookBase* res = findById(resourceId);
    if (res == nullptr) {
        std::cout << "  [失败] 馆藏中没有该资源：" << resourceId << '\n';
        return false;
    }

    return reader->renewBook(res, m_today);
}

// 读者管理：登记、注销，有未还不能注销。

// 接管所有权；编号重复时拒绝。
bool Library::addReader(Reader* reader) {
    if (reader == nullptr) {
        std::cout << "  [失败] 读者指针为空。\n";
        return false;
    }
    if (findReaderById(reader->getId()) != nullptr) {
        std::cout << "  [失败] " << reader->getIdLabel() << " " << reader->getId()
                  << " 已存在，不重复登记。\n";
        delete reader;
        return false;
    }
    m_readers.push_back(reader);

    std::cout << "  [登记] " << reader->getReaderType() << " " << reader->getName()
              << "（" << reader->getIdLabel() << " " << reader->getId()
              << "，可借 " << reader->getMaxBorrow() << " 种）\n";
    return true;
}

// 有未还或欠款时拒绝注销。
bool Library::removeReader(const std::string& id) {
    for (std::vector<Reader*>::iterator it = m_readers.begin();
         it != m_readers.end(); ++it) {
        Reader* reader = *it;
        if (reader == nullptr || reader->getId() != id) continue;

        if (reader->getBorrowedCount() > 0) {
            std::cout << "  [失败] " << reader->getName() << " 还有 "
                      << reader->getBorrowedCount() << " 种资源未归还，不能删除。\n";
            return false;
        }

        std::cout << "  [注销] " << reader->getReaderType() << " " << reader->getName()
                  << "（" << reader->getId() << "）\n";
        delete reader;
        m_readers.erase(it);
        return true;
    }

    std::cout << "  [失败] 未找到读者：" << id << '\n';
    return false;
}

// 按编号找，没有返回 nullptr。
Reader* Library::findReaderById(const std::string& id) {
    for (Reader* r : m_readers) {
        if (r != nullptr && r->getId() == id) return r;
    }
    return nullptr;
}

// 只读版本。
const Reader* Library::findReaderById(const std::string& id) const {
    for (const Reader* r : m_readers) {
        if (r != nullptr && r->getId() == id) return r;
    }
    return nullptr;
}

// 走虚函数，学生和教师各打各的。
void Library::showAllReaders() const {
    if (m_readers.empty()) {
        std::cout << "  （暂无登记读者）\n";
        return;
    }

    std::cout << "  " << text::padTo("类型", 8) << text::padTo("编号", 14)
              << text::padTo("姓名", 12) << text::padTo("院系", 26)
              << text::padTo("已借/上限", 14) << "未缴罚款\n";
    std::cout << "  " << std::string(84, '-') << "\n";

    for (const Reader* r : m_readers) {
        const std::string borrowed = std::to_string(r->getBorrowedCount()) +
                                     "/" + std::to_string(r->getMaxBorrow());
        std::cout << "  " << text::padTo(r->getReaderType(), 8)
                  << text::padTo(r->getId(), 14)
                  << text::padTo(r->getName(), 12)
                  << text::padTo(r->getDepartment(), 26)
                  << text::padTo(borrowed, 14)
                  << (r->getUnpaidFine() > 0 ? text::money(r->getUnpaidFine()) : "—")
                  << "\n";
    }
}

// 查询与统计：分类统计、搜索、逾期，都只读。

// 按类型名分组，新类型自动建项。
std::vector<ResourceStat> Library::getStatistics() const {
    std::vector<ResourceStat> result;

    for (const BookBase* r : m_resources) {
        if (r == nullptr) continue;

        const std::string name = r->getTypeName();  // 虚函数：对象自己回答

        std::size_t k = 0;
        while (k < result.size() && result[k].typeName != name) ++k;

        if (k == result.size()) {  // 没见过这种类型 → 新建桶
            ResourceStat fresh;
            fresh.typeName  = name;
            fresh.kinds     = 0;
            fresh.total     = 0;
            fresh.available = 0;
            result.push_back(fresh);
        }

        result[k].kinds     += 1;
        result[k].total     += r->getTotalCount();
        result[k].available += r->getAvailableCount();
    }

    return result;
}

// 只排版，统计由 getStatistics 算。
void Library::showStatistics() const {
    const std::vector<ResourceStat> stats = getStatistics();

    std::cout << "  " << std::string(58, '-') << "\n"
              << "  " << text::padTo("资源类型", 12) << "| " << text::padTo("种类数", 9)
              << "| " << text::padTo("总数量", 9) << "| " << text::padTo("可借数量", 11)
              << "| 外借中\n"
              << "  " << std::string(58, '-') << "\n";

    int kindsSum = 0, totalSum = 0, availSum = 0;
    for (const ResourceStat& s : stats) {  // 范围 for 遍历 vector
        std::cout << "  " << text::padTo(s.typeName, 12)
                  << "| " << text::padTo(std::to_string(s.kinds), 9)
                  << "| " << text::padTo(std::to_string(s.total), 9)
                  << "| " << text::padTo(std::to_string(s.available), 11)
                  << "| " << (s.total - s.available) << "\n";
        kindsSum += s.kinds;
        totalSum += s.total;
        availSum += s.available;
    }
    std::cout << "  " << std::string(58, '-') << "\n"
              << "  合计：" << kindsSum << " 种 / " << totalSum
              << " 件 / 可借 " << availSum << " 件 / 外借中 "
              << (totalSum - availSum) << " 件\n";
}

// 名称、编号、出版方任一命中即可，忽略大小写。
std::vector<const BookBase*> Library::search(const std::string& keyword) const {
    std::vector<const BookBase*> result;
    if (keyword.empty()) return result;

    const std::string key = text::toLower(keyword);
    for (const BookBase* r : m_resources) {
        if (r == nullptr) continue;

        if (text::toLower(r->getTitle()).find(key)     != std::string::npos ||
            text::toLower(r->getId()).find(key)        != std::string::npos ||
            text::toLower(r->getPublisher()).find(key) != std::string::npos) {
            result.push_back(r);  // push_back 追加进容器
        }
    }
    return result;
}

// 按类型名筛选。
std::vector<const BookBase*> Library::filterByType(const std::string& typeName) const {
    std::vector<const BookBase*> result;
    for (const BookBase* r : m_resources) {
        if (r != nullptr && r->getTypeName() == typeName) {
            result.push_back(r);
        }
    }
    return result;
}

// 系统日期生成。
std::vector<OverdueItem> Library::getOverdueReport(double finePerDay) const {
    return getOverdueReport(m_today, finePerDay);
}

// 按逾期天数降序，先催最久的。
std::vector<OverdueItem> Library::getOverdueReport(const Date& today,
                                                   double finePerDay) const {
    std::vector<OverdueItem> report;

    for (const Reader* reader : m_readers) {
        if (reader == nullptr) continue;

        const std::vector<Reader::OverdueInfo> overdue =
            reader->getOverdueInfos(today, finePerDay);

        for (const Reader::OverdueInfo& info : overdue) {
            OverdueItem item;
            item.readerId      = reader->getId();
            item.readerName    = reader->getName();
            item.readerType    = reader->getReaderType();
            item.resourceId    = info.resourceId;
            item.resourceTitle = info.resourceTitle;
            item.overdueDays   = info.overdueDays;
            item.fine          = info.fine;
            report.push_back(item);
        }
    }

    std::sort(report.begin(), report.end(),
              [](const OverdueItem& a, const OverdueItem& b) {
                  return a.overdueDays > b.overdueDays;  // 逾期多的排前面
              });

    return report;
}

// 读者不存在时给提示。
void Library::showReaderRecords(const std::string& readerId) const {
    const Reader* reader = findReaderById(readerId);
    if (reader == nullptr) {
        std::cout << "  [失败] 未找到读者：" << readerId << '\n';
        return;
    }

    std::cout << "\n  " << reader->getReaderType() << " " << reader->getName()
              << "（" << reader->getIdLabel() << " " << reader->getId() << "）"
              << " 的借阅记录，共 " << reader->getRecords().size() << " 条\n";
    reader->printRecords(m_today);
}

// 遍历所有读者输出记录。
void Library::showAllRecords() const {
    if (m_readers.empty()) {
        std::cout << "  （暂无读者）\n";
        return;
    }

    for (const Reader* reader : m_readers) {
        if (reader->getRecords().empty()) continue;
        std::cout << "\n【" << reader->getReaderType() << "】" << reader->getName()
                  << "（" << reader->getId() << "）\n";
        reader->printRecords(m_today);
    }
}

// 存取：四个文件，坏行跳过不中断。

// 写馆藏、读者、记录、日期四个文件。
bool Library::saveAll(const Storage& storage) const {
    // 资源
    std::vector<std::string> resourceLines;
    resourceLines.push_back(kResourceHeader);
    for (const BookBase* r : m_resources) {
        if (r != nullptr) resourceLines.push_back(r->serialize());
    }
    if (!storage.writeLines(kResourceFile, resourceLines)) return false;

    // 读者
    std::vector<std::string> readerLines;
    readerLines.push_back(kReaderHeader);
    for (const Reader* r : m_readers) {
        if (r != nullptr) readerLines.push_back(r->serialize());
    }
    if (!storage.writeLines(kReaderFile, readerLines)) return false;

    // 借阅记录
    // 记录挂在读者身上，所以写盘时要由读者提供自己的 id 作为外键。
    std::vector<std::string> recordLines;
    recordLines.push_back(kRecordHeader);
    for (const Reader* r : m_readers) {
        if (r == nullptr) continue;
        for (const BorrowRecord& record : r->getRecords()) {
            recordLines.push_back(record.serialize(r->getId()));
        }
    }
    if (!storage.writeLines(kRecordFile, recordLines)) return false;

    // 系统日期
    std::vector<std::string> metaLines;
    metaLines.push_back("# LibrarySystem meta v1  (yyyy-mm-dd)");
    metaLines.push_back(m_today.toString());
    return storage.writeLines(kMetaFile, metaLines);
}

// 逐行交给工厂，坏行跳过。
bool Library::loadAll(const Storage& storage) {
    if (!storage.ensureDir()) {
        std::cout << "  [错误] 无法创建数据目录：" << storage.getDir() << '\n';
        return false;
    }

    clearAll();

    std::vector<std::string> lines;

    // 系统日期
    if (storage.readLines(kMetaFile, lines) && !lines.empty()) {
        bool ok = false;
        const Date saved = Date::fromString(lines[0], &ok);
        if (ok) m_today = saved;
    }

    // 资源
    // 坏行跳过并计数，别让一条脏数据毁掉整个文件。
    if (storage.readLines(kResourceFile, lines)) {
        int bad = 0;
        for (const std::string& line : lines) {
            std::string error;
            BookBase* resource = ResourceFactory::createResource(line, &error);
            if (resource != nullptr) {
                m_resources.push_back(resource);
            } else {
                ++bad;
                std::cout << "  [警告] 资源记录被跳过：" << error << '\n';
            }
        }
        if (bad > 0) {
            std::cout << "  [警告] 共 " << bad << " 条资源记录无法解析，已跳过。\n";
        }
    }

    // 读者
    if (storage.readLines(kReaderFile, lines)) {
        int bad = 0;
        for (const std::string& line : lines) {
            std::string error;
            Reader* reader = ResourceFactory::createReader(line, &error);
            if (reader != nullptr) {
                m_readers.push_back(reader);
            } else {
                ++bad;
                std::cout << "  [警告] 读者记录被跳过：" << error << '\n';
            }
        }
        if (bad > 0) {
            std::cout << "  [警告] 共 " << bad << " 条读者记录无法解析，已跳过。\n";
        }
    }

    // 借阅记录
    if (storage.readLines(kRecordFile, lines)) {
        int orphan = 0;
        for (const std::string& line : lines) {
            std::string readerId;
            BorrowRecord record;
            if (!BorrowRecord::parse(line, readerId, record)) continue;

            Reader* owner = findReaderById(readerId);
            if (owner == nullptr) {
                ++orphan;  // 读者被删了但记录还在 → 孤儿记录
                continue;
            }
            owner->addRecord(record);
        }
        if (orphan > 0) {
            std::cout << "  [警告] 有 " << orphan
                      << " 条借阅记录找不到对应读者，已忽略。\n";
        }
    }

    return true;
}

// 启动时确认数据规模。
void Library::print() const {
    std::cout << "========================================\n"
              << "  图书馆当前状态\n"
              << "  系统日期：" << m_today.toString() << '\n'
              << "  资源种类：" << m_resources.size() << " 种\n"
              << "  登记读者：" << m_readers.size() << " 人\n"
              << "========================================\n";
}
