# LibrarySystem（Project1）

面向对象程序设计（C++）课程设计 · 图书馆借阅管理系统
学号 5120250877 · 姓名 陈衡 · 计算机 2504

本工程采用**单目录（flat）**结构：所有 `.h`、`.cpp` 都在 `Project1\` 下，不分子目录。

---

## 一、怎么运行

1. 用 Visual Studio 打开 `..\Project1.slnx`（或直接双击 `Project1.vcxproj`）；
2. 选择 `Debug | x64`，按 F5；
3. 数据文件会自动生成在**工作目录**的 `data\` 下（VS 默认就是工程目录）。

删除 `data\` 再运行 = 恢复初始演示数据。

若用命令行（MinGW）：

```bat
g++ -std=c++14 -I . -Wall -Wextra -Wsuggest-override -o Project1.exe *.cpp
```

## 二、默认账号

| 账号 | 密码 | 角色 | 关联读者 |
| --- | --- | --- | --- |
| `admin` | `admin123` | 管理员 | — |
| `student01` | `123456` | 学生 | 2025001 张明 |
| `teacher01` | `123456` | 教师 | T1001 陈老师 |

## 三、文件清单（36 个）

**资源体系（继承 + 多态）**

| 文件 | 说明 |
| --- | --- |
| `BookBase.h/.cpp` | 抽象基类：6 个纯虚函数 + 虚析构 + 序列化接口 |
| `Book.h/.cpp` | 一般图书（ISBN / 作者 / 价格 / 页数，借期 30 天） |
| `Magazine.h/.cpp` | 杂志（ISSN / 年 / 期 / 单价，借期 7 天） |
| `EResource.h/.cpp` | 电子资源（格式 / 大小 / URL / 授权数，借期 15 天） |
| `VideoDisc.h/.cpp` | 音像光盘（ISRC / 载体 / 时长 / 语种，借期 3 天，仅教师可借） |

**借阅人体系（继承 + 多态）**

| 文件 | 说明 |
| --- | --- |
| `Reader.h/.cpp` | 借阅人抽象基类：额度、借还、续借、记录、罚款 |
| `Student.h/.cpp` | 学生（默认 5 种，不能借光盘） |
| `Teacher.h/.cpp` | 教师（默认 10 种，全部可借） |

**基础设施**

| 文件 | 说明 |
| --- | --- |
| `Date.h/.cpp` | 日期：合法性校验、天数换算、解析/格式化 |
| `BorrowRecord.h/.cpp` | 借阅记录：组合两个 Date、逾期天数、罚款、续借 |
| `TextUtil.h/.cpp` | UTF-8 显示宽度、补白/截断、字段切分、数值转换 |
| `Storage.h/.cpp` | fstream 封装：目录、逐行读、原子写（tmp→bak→重命名） |
| `ResourceFactory.h/.cpp` | 按类型标签重建资源/读者对象（读盘侧） |
| `Account.h/.cpp` | 账号：密码存 FNV-1a 散列 |
| `UserManager.h/.cpp` | 登录认证、开通/删除账号、改密/重置 |

**业务与界面**

| 文件 | 说明 |
| --- | --- |
| `Library.h/.cpp` | 馆藏 + 读者 + 借还 + 统计 + 存盘（vector 组织） |
| `ConsoleUI.h/.cpp` | 登录、管理员/读者菜单、输入校验 |
| `DemoData.cpp` | 首次运行的演示数据（10 种馆藏 / 5 位读者 / 含逾期记录） |
| `main.cpp` | 装配 Storage / Library / UserManager，进入界面循环 |

## 四、阶段对应

| 实验 | 落点 |
| --- | --- |
| 三 继承与派生 | `BookBase` → 4 个资源子类；8 项馆藏功能 |
| 四 多态与虚函数 | 纯虚函数、虚析构、模板方法 `printInfo/printDetail`、`getTypeName` 分组统计 |
| 五 vector | `vector<BookBase*>`、`vector<Reader*>`、`vector<BorrowRecord>`，`push_back/size/erase/clear` |
| 六 fstream | `Storage` + `serialize/loadDetail` + `ResourceFactory`，5 个数据文件 |
| 七 完整应用 | 登录、角色权限、增删改查、借还续借、罚款、系统日期、演示数据 |

## 五、数据文件格式

```
data/resources.dat   TYPE|id|title|publisher|total|available|offline|特有字段...
data/readers.dat     TYPE|id|name|department|maxBorrow|unpaidFine|特有字段
data/records.dat     readerId|resourceId|resourceTitle|borrowDate|dueDate|returned|renewCount
data/accounts.dat     username|passwordHash|ROLE|readerId
data/meta.dat        系统日期 yyyy-mm-dd
```

字段用 `|` 分隔，写入前会把内容里的 `|` 和换行替换成空格（`text::cleanField`）。

> 源码均为 **UTF-8 带 BOM**，工程已加 `/utf-8`。若手动新建文件，务必保持这两个条件，
> 否则 MSVC 会按 GBK 解析中文，报 C4819 和一堆假的"不是成员"错误。
