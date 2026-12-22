# Qt Snake Lab

以经典贪吃蛇为切入点，系统学习 **Qt 6、QML、C++ 与 MVVM** 的桌面练习项目。应用通过 CMake FetchContent 接入 [Caliburn.Micro.Qt v1.5.0](https://github.com/soapgu/caliburn-micro-qt/tree/v1.5.0)，使用框架 IoC 组织对象创建，Boost.Ext.DI 负责业务构造注入。

项目按交互原型、软件设计、工程实现、测试及跨平台验收推进，不设固定完成日期。学习重点是使用框架组织业务、输入与状态流、Qt 模型/通知和对象所有权。

> **已实现阶段 6「完整应用」。** Qt 版已接入未结束局的重开与返回确认、失焦暂停及焦点恢复。跨平台分发验收见阶段 7。

直接打开[交互原型](prototype/index.html)试玩，无需安装依赖。设计入口：[交互原型说明](docs/贪吃蛇交互原型说明.md)、[Qt 实现方案](docs/贪吃蛇Qt实现方案.md)、[Qt 源码结构设计](docs/贪吃蛇Qt源码结构设计.md)。

## 1. 学习目标与首版边界

- QML 页面/组件、布局、样式、属性绑定、信号、输入及焦点。
- C++ 与 QML 的类型注册、Q_PROPERTY/NOTIFY、Q_INVOKABLE 和枚举桥接。
- 使用框架的 Screen、Conductor、ViewLocator/ViewHost、Bootstrapper 和异步窗口服务组织业务。
- 使用框架 IoC 与 Boost.Ext.DI 构造注入业务 VM，区分对象创建、QObject 所有权与逻辑 Parent。
- QAbstractListModel 的角色与变化通知、会话状态机、单次计时和本地持久化。
- 可重复构建、分层测试、持续集成和 macOS/麒麟原生验收。

```text
键盘或按钮 → 显式 QML 方法调用 → 业务 ViewModel
           → 会话与纯 C++ 规则 → 属性/模型通知 → QML 绑定刷新
```

首版包含开始、暂停、继续、重开、返回首页、三档难度、按难度最高分、失败/胜利结算。不包含联网排行、存档续玩、障碍、穿墙、音效、移动端或其他游戏；扩展在首版验收后单独设计。

## 2. 技术基线与框架接入

| 项目 | 目标选择 |
| --- | --- |
| Qt / 语言 | Qt 6.8.3、C++17、QML、Qt Quick Controls |
| 构建 | CMake 3.21 及以上、Ninja、Qt Creator |
| MVVM 框架 | Caliburn.Micro.Qt v1.5.0，FetchContent 固定标签 |
| 业务装配 | 框架 IoC / IoCAdapter / InstanceProvider，后端为应用自有的 Boost.Ext.DI v1.3.2 |
| QML 模块 | QtSnakeLab 1.0，qt_add_qml_module 静态模块 |
| 数据 | SettingsService + QSettings，难度和三档最高分 |
| 自动测试 | Qt Test、Qt Quick Test、CTest、qmllint |
| 原生平台 | macOS arm64、银河麒麟 Linux x86_64 |
| CI | macOS 与通用 Linux；麒麟单独原生验收 |

根 CMake 在完成 Qt 初始化后、创建业务 QML 模块前接入框架：

```cmake
include(FetchContent)
set(CALIBURN_BUILD_EXAMPLE OFF CACHE BOOL "不构建框架示例" FORCE)
set(CALIBURN_BUILD_TESTS OFF CACHE BOOL "不构建框架测试" FORCE)
FetchContent_Declare(CaliburnMicroQt
    GIT_REPOSITORY https://github.com/soapgu/caliburn-micro-qt.git
    GIT_TAG v1.5.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(CaliburnMicroQt)
```

业务模块声明 `DEPENDENCIES TARGET CaliburnMicroQt` 并链接公开目标 `Caliburn::MicroQt`；C++ 使用 `<CaliburnMicroQt/类型名.h>`，QML 使用 `import Caliburn.Micro.Qt 1.0`。静态插件注册、业务资源别名和本地覆盖命令见[接入方案](docs/贪吃蛇Qt实现方案.md#21-fetchcontent-与模块链接)。框架不提供安装导出的 find_package 接口，业务不依赖其示例模块或示例 DI/spdlog 目标。

首次配置下载固定版本。升级时更新标签、重新运行 CMake 配置并复验集成。本地联调用 `FETCHCONTENT_SOURCE_DIR_CALIBURNMICROQT` 指向已有框架源码，覆盖时记录实际框架提交。公共预设不写个人 Qt/源码路径，个人路径放不提交的 CMakeUserPresets.json。

### 本地构建与启动

将 `QT_ROOT` 设为 Qt 6.8.3 kit 的路径，确保 Ninja 在 PATH 中：

```sh
cmake --preset debug -DCMAKE_PREFIX_PATH="$QT_ROOT"
cmake --build --preset debug
cmake --build --preset debug --target all_qmllint
ctest --preset debug
```

macOS 运行 `open build/debug/bin/QtSnakeLabApp.app`，Linux 从图形会话运行 `./build/debug/bin/QtSnakeLabApp`。Qt Creator 与本地覆盖的用法见[贡献说明](CONTRIBUTING.md)。

## 3. 玩法、页面与交互

界面为现代简洁街机风，深色棋盘、绿色蛇身、橙色食物和简体中文。首页与游戏是页面导航；暂停和结算是棋盘上的覆盖层；重开/返回确认使用框架内置独立模态窗口。

| 规则 | 首版约定 |
| --- | --- |
| 棋盘与初始蛇 | 固定 20 × 20；头到尾 (10,10)、(9,10)、(8,10)，初始向右，长度 3 |
| 食物与得分 | 一个食物，只在空格生成；每吃一个增长一格并加 10 分 |
| 转向 | 禁止反向；每移动周期只接受第一次有效转向，同向/无效请求不占机会 |
| 尾格 | 未增长可进入本步腾出的尾格，增长时仍参与身体碰撞 |
| 失败与胜利 | 撞墙/撞身体失败，保留最后合法棋盘；填满 400 格胜利，最高可能分 3970 |
| 难度 | 简单 240 ms、普通 160 ms、困难 100 ms；默认普通，仅首页修改，本局固定速度 |
| 最高分 | 各难度独立，终局结算一次；放弃/退出未结束局不结算 |

方向键/WASD 转向，空格暂停或继续，Esc 在运行时暂停；忽略按键自动重复。按钮消费空格后不再触发页面操作，确认窗口隔离底层输入。失焦自动暂停，恢复焦点由玩家主动继续；继续重新等待完整间隔，不追赶积压。

未结束时重开/返回先暂停并确认，接受后执行；取消、Esc、关闭确认窗口或展示失败均保持暂停。结算后再玩或返回无需确认。开始/继续/重开焦点到棋盘，取消确认到继续按钮，终局到再玩，返回到首页开始；焦点由业务 QML 管理。

初始窗口 1280 × 800，验收同时覆盖 800 × 600；内容宽度小于 700 时上下排列，允许纵向滚动，不横向溢出。缩放仅改变显示尺寸，不改变逻辑棋盘。

## 4. MVVM 与业务职责

本节描述首版目标。当前阶段已实现 Shell、Home 和窗口服务的装配。

框架能力直接复用，不在本项目重新实现通用 MVVM 层。旧设计中的 ViewRegistry、ActionBinding、DialogService、DialogHost 和业务自建确认框已撤销；业务操作采用显式 QML 绑定，不存在自动动作装配。

```mermaid
flowchart TB
    Bootstrap["AppBootstrapper"] --> Provider["框架 InstanceProvider：持有一个业务注入器"]
    Bootstrap -->|无参根工厂调用 IoC::Create| Shell["Shell：框架集合型 Conductor"]
    Provider -->|创建| Shell
    Provider -->|按需创建| Game
    Shell --> Home["常驻 Home → Difficulty"]
    Shell --> Game["按需 Game：框架集合型 Conductor"]
    Game --> Parts["固定 Board / GameStatus"]
    Game --> Overlay["activeItem：空 / Pause / Result"]
    Game --> Windows["框架 IWindowManager → 内置模态确认窗口"]
    Shell --> Views["框架 ViewLocator / ViewHost → typed 业务 View"]
    Game --> Session["GameSessionService：会话状态与单次计时"]
    Parts --> Session
    Session --> Core["SnakeGame：无 Qt 规则核心"]
    Session --> Clock["ITickSource → QtTickSource"]
    Session --> Settings["SettingsService：唯一设置记录与精确通知"]
    Home --> Settings
    Settings --> Store["ISettingsStore → QSettingsStore"]
```

- **启动与装配**：main 创建应用与业务运行依赖。AppBootstrapper 安装 Provider、登记搜索根和无参 Shell 根工厂。框架绑定 IoC 并解析共享窗口服务。根工厂通过 `IoC::Create<ShellViewModel>()` 创建 Shell，随后 `displayRootViewFor<ShellViewModel>()` 将 Shell 的所有权交给窗口服务，由主窗口独占。
- **页面与寿命**：启动只创建 Shell/Home/Difficulty。开始时，Shell 直接调用 `IoC::Create<GameViewModel>()` 按需创建 Game。暂停、结算、再玩保留 Game，返回成功后由 Shell 选择 Home、通过框架 closeItem 关闭 Game；框架协调 View 先于 VM 释放。Home VM 保留，Home View 返回时重建。
- **覆盖层**：Game 自身管理 Pause/Result，重写空项选择策略使 Running/Ready 可选择空；不沿用集合默认“选择相邻项”的语义。
- **业务规则**：会话唯一持有 SnakeGame，五状态与 Screen 生命周期分开。棋盘模型固定 400 行，只有 row/column/cellType 角色，只投影核心快照。
- **绑定与确认**：每个 View 一个 typed viewModel；原生 Button/Keys 直接读取 canXxx 并调用方法，VM/会话复核条件。Game 通过 QFuture<DialogResult> 处理确认，确认期间禁止重复操作，页面停用时请求关闭弹窗，异步回调绑定到 Game 的生命周期。

SettingsService 唯一保存内存设置，负责默认值、业务校验、最高分 max、保存组织及 selectedDifficultyChanged/highScoreChanged(difficulty)；所需 VM 直接注入它并按难度过滤。ISettingsStore 只 load/save，QSettingsStore 严格解码，固定 soapgu / QtSnakeLab 与 v1/difficulty、v1/highScores/{easy,normal,hard} 四个键。

存储失败保留内存与未保存标记，下一次正常保存重试，不增加产品提示、故障入口或后台重试。测试用隔离 INI/内存存储。业务服务长于全部 VM；集合项由框架接管，固定子 VM/模型用 QObject 父树，退出时窗口服务先释放根 View，再销毁 Shell，最后由 Bootstrapper 解绑 IoC。逻辑 Parent 与 QObject parent 的区别及完整接口见[源码结构设计](docs/贪吃蛇Qt源码结构设计.md)。

## 5. 文档与目标目录

| 文档 | 内容与状态 |
| --- | --- |
| [交互原型说明](docs/贪吃蛇交互原型说明.md) | 网页行为、历史评审证据和 Qt 差异；原型资源保持独立 |
| [Qt 实现方案](docs/贪吃蛇Qt实现方案.md) | 框架 IoC 接入、职责、玩法、确认/焦点、实施步骤与验收 |
| [Qt 源码结构设计](docs/贪吃蛇Qt源码结构设计.md) | 已实现的工程基础、规则、会话、设置和首页难度，以及后续业务源码设计 |

```text
qt-snake-lab/
├── README.md、docs/、prototype/         # 文档与历史网页原型
├── src/
│   ├── app/                            # AppBootstrapper、Provider、构造注入与入口
│   ├── domain/                         # 无 Qt 规则核心
│   ├── application/                    # 会话、设置与抽象依赖
│   ├── infrastructure/                 # QTimer、QSettings
│   └── viewmodels/                     # 业务 VM、模型、枚举
├── qml/views/、qml/theme/               # 八个业务 View 与主题
├── third_party/boost-di/                # 业务 DI 单头文件与许可证
├── tests/cpp/、tests/qml/、tests/support/
├── scripts/、.github/workflows/
├── CMakeLists.txt
└── CMakePresets.json
```

上图包含首版目标目录。当前已具备规则库、会话与设置服务、Qt 计时与存储实现、Shell/Home/Difficulty 及含棋盘和局内状态的 Game 页、C++ 测试、CI 与构建预设。项目规则见 [AGENTS.md](AGENTS.md)，变更见[变更记录](CHANGELOG.md)，项目许可见 [MIT 许可证](LICENSE)。

## 6. 分阶段实施与验证

| 阶段 | 状态 | 交付与验收 |
| --- | --- | --- |
| 0．规划发布 | 历史已完成 | 独立仓库及中文 README |
| 1．交互原型 | 历史评审通过 | 完整网页流程；记录仍以 2026-09-30 实测为准 |
| 2．软件设计 | 本次已修订 | 框架 IoC、单一业务 Provider、按需 Game 创建与内置确认窗口 |
| 3．工程基础 | 已实现 | Qt 工程、框架与静态插件接入、Provider 和最小 Shell/Home、预设、集成测试与 CI 工作流 |
| 4．规则与会话 | 已实现 | 单步规则、单次计时、暂停恢复、终局结算、设置持久化及测试 |
| 5．MVVM 闭环 | 已完成 | 支持选难度、开局、移动、计分、暂停继续、终局再玩和返回 |
| 6．完整应用 | 已实现并通过 macOS 本地验收 | 确认、焦点、样式、Game 动态回收、最高分及重启恢复 |
| 7．跨平台交付 | 未实施 | macOS/麒麟原生 GUI 和脱离构建目录分发验收 |

每阶段先复核接口，再实现和验证，最后按证据更新状态。项目代码未实施时不把设计表格或框架示例测试记为本项目验收通过。

框架接入测试已覆盖共享窗口服务身份，会话与设置测试已覆盖五种状态、单次计时、严格解码和精确通知。本地集成测试已覆盖共享业务服务、Game 按需创建与关闭、异步确认、棋盘模型和 QML 实际输入。框架只做业务接入集成验证，不在项目里复制通用框架测试。

GUI 检查包含真实焦点、按钮原生空格、重复键过滤、独立模态窗口、失焦暂停、尺寸、高 DPI 和重启设置。macOS arm64 与麒麟 x86_64 分别原生构建和启动；macOS .app 与麒麟应用目录包均待制作。离屏测试、通用 Linux CI 不替代麒麟原生 GUI/分发验收。

阶段验证结果见[工程接入验收记录](docs/贪吃蛇Qt实现方案.md#工程与框架接入验收记录)、[规则核心验收记录](docs/贪吃蛇Qt实现方案.md#规则核心验收记录)、[会话与设置验收记录](docs/贪吃蛇Qt实现方案.md#会话与设置验收记录)、[业务装配与首页难度验收记录](docs/贪吃蛇Qt实现方案.md#业务装配与首页难度验收记录)、[开局与页面导航验收记录](docs/贪吃蛇Qt实现方案.md#开局与页面导航验收记录)、[棋盘与输入验收记录](docs/贪吃蛇Qt实现方案.md#棋盘局内状态与方向输入验收记录)和[暂停与结算验收记录](docs/贪吃蛇Qt实现方案.md#暂停与结算覆盖层验收记录)。网页原型的语法检查、19 项临时规则与会话断言及试玩记录见原型说明。

## 7. 项目约定与后续扩展

README、设计、项目规则和界面使用简体中文，代码标识使用英文。学习资料与游戏项目保持独立，不复制私有业务内容、内部图片或个人机器路径。文档区分设计目标、历史证据和当前实现；不存在的目标文件只用代码路径，不创建失效文件链接。

代码变更不主动提交，明确请求提交后使用 git-cz，按全局约定记录真实 Agent/完整模型。每阶段区分自动验证、实机验证和未验证，不用原型或 Mock 代替真实框架及目标平台证据。

首版以后再单独考虑障碍/穿墙、可配置棋盘、音效/主题、存档/回放、联网排行或 Android 触控，均不属于首版承诺。

## 8. 学习资料与官方参考

### 配套学习资料

已有学习笔记整理在 [Qt 学习资料仓库](https://github.com/soapgu/qt_learn)：

- [Qt Quick/QML 学习资料](https://github.com/soapgu/qt_learn/blob/main/docs/QML学习资料.md)
- [Qt QML Signal 与分层事件流](https://github.com/soapgu/qt_learn/blob/main/docs/Qt%20QML%20Signal与分层事件流.md)
- [Qt Q_PROPERTY 与跨平台双向绑定对照](https://github.com/soapgu/qt_learn/blob/main/docs/Qt%20Q_PROPERTY与跨平台双向绑定对照.md)
- [Qt 元对象系统与 QML 类型注册](https://github.com/soapgu/qt_learn/blob/main/docs/Qt元对象系统与QML类型注册.md)
- [银河麒麟 Qt 6.8.3 环境安装操作手册](https://github.com/soapgu/qt_learn/blob/main/docs/银河麒麟Qt6环境安装操作手册.md)

### Qt 官方参考

- [C++ 属性、方法和信号暴露给 QML](https://doc.qt.io/qt-6.8/qtqml-cppintegration-exposecppattributes.html)
- [使用 qt_add_qml_module 组织 QML 模块](https://doc.qt.io/qt-6.8/qt-add-qml-module.html)
- [QAbstractListModel](https://doc.qt.io/qt-6.8/qabstractlistmodel.html)
- [Qt Test](https://doc.qt.io/qt-6.8/qttest-index.html)
- [Qt Quick Test](https://doc.qt.io/qt-6.8/qtquicktest-index.html)

官方链接使用 Qt 6.8 文档系列，网站可能显示该系列较新的补丁版；本项目规划的构建与验收基线仍为 Qt 6.8.3。

框架接入参考 [v1.5.0 发布说明](https://github.com/soapgu/caliburn-micro-qt/releases/tag/v1.5.0)、[Bootstrapper](https://github.com/soapgu/caliburn-micro-qt/blob/v1.5.0/docs/Bootstrapper.md)和[独立消费工程](https://github.com/soapgu/caliburn-micro-qt/tree/v1.5.0/examples/standalone)。升级后重新核对公开接口与业务集成结果。
