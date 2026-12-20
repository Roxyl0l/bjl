# 错高峰 · 浙江农林大学东湖校区校园导航系统

一个使用 C++17 编写的控制台导航系统。输入出发时间、当前位置和目的地，程序会根据课表统计路口拥挤程度，在字符地图上显示一条避开拥挤路口的步行路线。

## 一、三个文件夹的分工

项目按职责分为三个模块目录，三人各负责一个模块，共享同一份 `data` 数据：

| 文件夹 | 负责人 | 负责内容 | 主要接口 |
|---|---|---|---|
| [Map/](Map/) | 成员一 | 地点、道路图、道路管理、地图绘制、终端输入输出 | [MapModule.h](Map/MapModule.h) 的 `graph()`、`display()`、`manageRoads()` |
| [Traffic/](Traffic/) | 成员二 | 学生课表、路口人数、拥挤等级、统计、公告 | [TrafficModule.h](Traffic/TrafficModule.h) 的 `service()`、`showTrafficForTime()`、`manageAnnouncements()` |
| [Navigation/](Navigation/) | 成员三 | 登录注册、导航搜索、评论、学生端和管理端菜单 | [Navigation.h](Navigation/Navigation.h) 的 `findRoute()`、[SystemUI.h](Navigation/SystemUI.h) 的 `run()` |
| [data/](data/) | 三人共用 | 地图、路网、课表、账号、公告和评论数据 | 数据文件说明见下文 |

三个模块之间的关系：

- `Map` 维护唯一的路网对象 `CampusMap`，提供地点、道路查询和道路修改功能；同时通过 `MapDisplay` 负责字符地图绘制。
- `Traffic` 根据 `schedule.csv` 中的学生课表，在指定时间统计各统计路口的人数，并转换成畅通、一般、拥挤三个等级；公告管理也放在这个模块。
- `Navigation` 负责登录注册、路线搜索、评论和学生端/管理端界面，使用 `Map` 的路网和 `Traffic` 的拥挤状态完成导航。
- 根目录的 [main.cpp](main.cpp) 创建地图、人流和界面对象，各模块在 `load()` 中读取自己负责的数据。三个模块共享同一个道路图，管理员修改道路后，后续查询直接使用修改后的图。

## 二、系统介绍

### 功能

**学生端**

- 注册、登录学生账号
- 输入时间、当前位置和目的地，查询推荐路线
- 在字符地图上查看路线方向、起终点、路口拥挤情况
- 查看上一次推荐路线经过的道路详情
- 对道路发表评论、查看道路评论
- 查看公告

**管理端**

- 查看指定时间的道路拥挤地图和人数最高的路口
- 管理道路：切换开放/关闭状态、修改道路、新增道路、删除道路
- 发布、修改、删除公告
- 查看并删除评论

### 导航与人流计算

系统把一天分为五个时段：07:00–08:00、08:00–11:30、11:30–13:30、13:30–17:00、17:00–22:00。时段交界的时间归入后一段，22:00 归入最后一段。

每次查询时，程序先根据所选时段统计每名学生的课表地点，并把人数累加到该地点对应的统计路口。设后台学生总人数为 `N`，则：

- 一般拥挤的起始人数为 `max(4, ceil(N × 4 / 30))`
- 拥挤的起始人数为 `max(8, ceil(N × 8 / 30))`

路线搜索只考虑开放道路，每一步的代价为：

- 道路长度
- 加上到达路口的拥挤代价：畅通 `0`、一般 `30`、拥挤 `100`

程序使用优先队列搜索代价最低的路线。界面显示的总长度只累计道路长度，拥挤代价值会单独显示。

### 地图与终端界面

- 学生登录后显示完整的 79 行字符地图
- 推荐道路保留原来的 `-`、`|` 形状并使用青色显示
- 方向用 `> < ^ v` 标记，起点、终点用 `S`、`E` 标记
- 红色 `!` 表示拥挤，黄色 `?` 表示一般
- 窄窗口会自动顺时针旋转地图，建议使用宽度至少 101 列的终端查看原方向
- 导航结果、公告和拥挤统计会停留到按回车返回；切换页面会清空当前终端标签页的滚动记录

## 三、项目结构

```text
.
├── main.cpp                程序入口
├── README.md               项目说明
├── cuo_gao_feng.exe        可直接运行的 Windows 程序
├── .vscode/
│   ├── tasks.json          VSCode 编译任务
│   └── launch.json         VSCode 运行/调试配置
├── Map/                    地图与道路模块
│   ├── CampusMap.h/.cpp    节点、地点、道路与路网
│   ├── Road.h/.cpp         道路对象
│   ├── MapDisplay.h/.cpp   字符地图绘制
│   ├── Console.h/.cpp      终端输入输出
│   └── MapModule.h/.cpp    地图模块接口与道路管理菜单
├── Traffic/                人流与公告模块
│   ├── Student.h/.cpp      学生课表数据
│   ├── Traffic.h/.cpp      时段、人数与拥挤等级
│   ├── Announcement.h/.cpp 公告管理
│   ├── CsvFile.h/.cpp      CSV 安全保存
│   └── TrafficModule.h/.cpp 人流模块接口与公告管理菜单
├── Navigation/             账号、导航与界面模块
│   ├── Auth.h/.cpp         登录与注册
│   ├── Comment.h/.cpp      道路评论
│   ├── Navigation.h/.cpp   路线搜索
│   └── SystemUI.h/.cpp     学生端、管理端菜单
└── data/                   运行所需数据
    ├── map.txt             字符地图
    ├── nodes.csv           路网节点
    ├── roads.csv           道路
    ├── places.csv          地点入口和统计路口
    ├── schedule.csv        模拟学生课表
    ├── users.csv           账号数据
    ├── announcements.csv   公告数据
    └── comments.csv        评论数据
```

## 四、运行方式

### 环境要求

- Windows
- C++17 编译器：MinGW-w64 的 `g++.exe`
- VSCode（可选）及 C/C++ 扩展
- 调试运行需要 `gdb.exe`
- 将 `g++`（以及 `gdb`）所在目录加入系统 `PATH`

### 在 VSCode 中运行

打开项目根目录后：

- `Ctrl+F5`：编译并运行，推荐直接演示使用
- `F5`：编译并调试运行
- `Ctrl+Shift+B`：只编译

编译任务会直接调用 `g++` 编译 `main.cpp` 和三个模块中的全部 `.cpp` 文件。编译前请先退出正在运行的程序。新增 `.cpp` 文件时，需要把它加入 [.vscode/tasks.json](.vscode/tasks.json) 的源文件列表。

### 直接运行程序

双击项目根目录的 [cuo_gao_feng.exe](cuo_gao_feng.exe)，或在项目根目录执行 `.\cuo_gao_feng.exe`。

程序默认读取可执行文件所在目录下的 `data` 文件夹。复制程序时，请把整个 `data` 文件夹和程序放在一起。也可以用第一个命令行参数指定另一份数据目录。

### 手动编译

如果不想使用 VSCode，可以在项目根目录执行：

```powershell
g++ -std=c++17 -O2 -static -o cuo_gao_feng.exe main.cpp Map/CampusMap.cpp Map/Road.cpp Map/MapDisplay.cpp Map/Console.cpp Map/MapModule.cpp Traffic/Student.cpp Traffic/Traffic.cpp Traffic/Announcement.cpp Traffic/CsvFile.cpp Traffic/TrafficModule.cpp Navigation/Navigation.cpp Navigation/Comment.cpp Navigation/Auth.cpp Navigation/SystemUI.cpp
```

### 演示账号

| 角色 | 用户名 | 密码 |
|---|---|---|
| 学生 | student | 123456 |
| 管理员 | admin | admin123 |

学生登录后选 `1`，依次输入 `11:30`、`XJ`、`JX`，按回车返回。可与 `08:00` 的推荐道路对比。账号文件使用课程演示用的明文格式，请只使用模拟密码。

## 五、数据文件

| 文件 | 用途 |
|---|---|
| [data/map.txt](data/map.txt) | 字符地图，包含已补充的道路 |
| [data/nodes.csv](data/nodes.csv) | 节点编号及在地图上的行、列位置 |
| [data/roads.csv](data/roads.csv) | 道路编号、两端节点、长度、开放状态、名称 |
| [data/places.csv](data/places.csv) | 地点名称、入口节点和用于统计人流的统计路口 |
| [data/schedule.csv](data/schedule.csv) | 50000 份模拟课表，每行依次为 `student_id,name,T1,T2,T3,T4,T5` |
| [data/users.csv](data/users.csv) | 登录与注册使用的账号、密码和角色 |
| [data/announcements.csv](data/announcements.csv) | 公告数据 |
| [data/comments.csv](data/comments.csv) | 道路评论数据 |
