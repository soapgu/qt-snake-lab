# 贪吃蛇 Qt 实现方案

## 1. 目标、基线与当前状态

依据[交互原型说明](贪吃蛇交互原型说明.md)和[离线原型](../prototype/index.html)，实现首页、难度选择、游戏、暂停、重开/返回确认及结算。沿用深色棋盘、绿色蛇身、橙色食物和简体中文界面，不要求像素级复制网页。

基线为 Qt 6.8.3、QML、C++17、CMake 3.21 及以上、Ninja；目标平台为 macOS arm64、银河麒麟 Linux x86_64。首版不含联网排行、存档续玩、障碍、穿墙、音效、移动端或原型评审工具，网页 JavaScript 和 localStorage 成绩不迁移到 Qt。

**2026-12-22 设计修订。** FetchContent 固定到 Caliburn.Micro.Qt `v1.5.0`。框架负责 Provider 的绑定、窗口服务解析与退出解绑，应用使用 Boost.Ext.DI v1.3.2 绑定业务依赖。Shell 和按需创建的 Game 共用同一个 Provider，确认继续使用框架内置独立模态窗口。

「工程与框架接入」已实现 Qt 工程、Shell/Home、装配层、集成测试和 CI 工作流。「规则核心」已实现纯 C++ 领域库及规则测试。「会话与设置」已实现状态机、单次计时、设置服务、持久化与测试。「业务装配与首页难度」已接入入口、Provider 和首页。「开局与页面导航」已接入开始游戏、简版游戏页及终局返回。「棋盘、局内状态与方向输入」已接入真实棋盘与键盘操作。「暂停与结算覆盖层」已接入暂停、继续、终局再玩和返回。「完整交互与释放」已接入未结束局确认、失焦暂停、焦点恢复和主题。后续章节描述实现与交付验收，文件与接口见[源码结构设计](贪吃蛇Qt源码结构设计.md)。

## 2. 框架接入与应用边界

### 2.1 FetchContent 与模块链接

框架公开 C++ 目标为 `Caliburn::MicroQt`，QML 导入为 `Caliburn.Micro.Qt 1.0`，头文件使用 `<CaliburnMicroQt/类型名.h>`。它是源码静态 QML 模块，目前没有安装导出的 `find_package(CaliburnMicroQt)` 接口。

根 CMake 中的接入片段如下：

```cmake
cmake_minimum_required(VERSION 3.21)
project(QtSnakeLab VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.8.3 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
set(QML_IMPORT_PATH "${QT_QML_OUTPUT_DIRECTORY}" CACHE STRING "Qt Creator 的 QML 导入目录")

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

业务 `QtSnakeLabModule` 使用 `qt_add_qml_module(... STATIC URI QtSnakeLab VERSION 1.0 CLASS_NAME QtSnakeLabModulePlugin RESOURCE_PREFIX /qt/qml DEPENDENCIES TARGET CaliburnMicroQt ...)`，显式列出业务 SOURCES/QML_FILES，公开链接 `Caliburn::MicroQt`。例如 `qml/views/HomeView.qml` 设置 `QT_RESOURCE_ALIAS views/HomeView.qml`，实际资源为 `qrc:/qt/qml/QtSnakeLab/views/HomeView.qml`。不把框架头文件或 QML 复制进业务模块，不重复注册框架类型。

采用框架独立消费示例的普通 `add_executable(QtSnakeLabApp MACOSX_BUNDLE ...)` 路径，链接 `QtSnakeLabModuleplugin`、`QtSnakeLabModule`、业务装配库及所需 Qt 目标；入口显式导入 `Q_IMPORT_QML_PLUGIN(CaliburnMicroQtPlugin)` 与 `Q_IMPORT_QML_PLUGIN(QtSnakeLabModulePlugin)`。应用 backing library 的链接用于传播公开头文件和使用要求，不能只链接插件。以后若改用 `qt_add_executable`，须同步核对自动导入，避免两种方式重复导入插件。

首次配置下载固定标签的源码。升级时更新标签，在 Qt Creator 中执行“运行 CMake”或在命令行重新配置，再构建并复验 IoC、窗口和业务集成。

本地联调仍使用同一 FetchContent 声明，通过命令行覆盖源码：

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_PREFIX_PATH="$QT_ROOT" \
  -DCMAKE_BUILD_TYPE=Debug \
  -DFETCHCONTENT_SOURCE_DIR_CALIBURNMICROQT="$CALIBURN_SOURCE"
cmake --build build/debug
```

`QT_ROOT` 为本机 Qt kit，`CALIBURN_SOURCE` 为已有框架检出目录；本地覆盖由用户维护检出内容，集成记录需标明实际框架提交。个人绝对路径只写命令或不提交的 `CMakeUserPresets.json`，公共预设不写开发机路径。网络下载过一次不等于可在全新构建目录离线配置；离线使用已有完整源码覆盖。切换源码来源时使用独立构建目录。

### 2.2 框架与业务职责

| 边界 | 已由框架提供 | 贪吃蛇应用负责 |
| --- | --- | --- |
| 属性与生命周期 | ViewModelBase、ScreenViewModel、Conductor 集合与关闭机制 | 业务属性、可用条件、子 VM 组合和会话投影 |
| 启动与视图 | BootstrapperBase、ViewLocator、ViewHost | AppBootstrapper、业务搜索根、typed View、资源别名 |
| 确认窗口 | IWindowManager、ConfirmationRequest、ConfirmActionViewModel 和内置 View | 确认文案、Game 交互锁、异步业务续接与失效检查 |
| 输入与操作 | 使用 Qt 原生属性绑定和 Keys | 显式 enabled/onClicked、键盘识别、焦点和业务前置检查 |
| 装配 | `IoC`、`ApplicationIoC<Factory>`、`InstanceProvider<Injector>`、Bootstrapper 绑定与解绑 | Boost.Ext.DI 绑定、显式 Shell 根工厂、按需创建 Game |

**迁移说明（旧设计已废弃）**：项目不再新增 `src/viewmodels/mvvm/`、`qml/mvvm/`，不实现 ViewRegistry、ActionBinding、ActionButton、KeyActionBinding、IDialogService、DialogService、DialogHost 或业务自己的 ConfirmAction VM/View。旧 `removeItem()`、`cancelFor()`、固定九对视图注册和手工根引擎装配契约撤销。业务操作使用显式 QML 绑定。

## 3. 目标结构、装配与生命周期

### 3.1 业务组合

```text
main：QGuiApplication → 业务运行依赖 → AppBootstrapper.run()
AppBootstrapper.configure：配置业务视图搜索根、安装 Provider、登记 Shell 根工厂
框架：绑定 IoC → 从 Provider 取得窗口服务 → 调用根工厂 → 显示根窗口
根工厂：IoC::Create<ShellViewModel>() → Home → Difficulty
开始游戏：Shell → IoC::Create<GameViewModel>()
ShellViewModel：框架 Collection.OneActive，Home 常驻、Game 按需创建
  ├─ HomeViewModel → HomeView.qml
  │   └─ DifficultyViewModel → DifficultyView.qml
  └─ GameViewModel：单项 Conductor → GameView.qml
      ├─ BoardViewModel → BoardView.qml → BoardCellModel（400 格投影）
      ├─ GameStatusViewModel → GameStatusView.qml
      └─ activeItem：空 / PauseViewModel / ResultViewModel → 暂停/结算覆盖层
Game 确认请求 → 同一个框架 IWindowManager → 内置独立模态确认窗口
GameSessionService → SnakeGame + ITickSource + SettingsService → ISettingsStore
```

八个业务 VM 为 Shell/Home/Difficulty/Game/Board/GameStatus/Pause/Result。Shell 使用 `Conductor<ScreenViewModel>::Collection::OneActive`，Game 使用单项 `Conductor<ScreenViewModel>`。各自的 QML 绑定继承的 activeItem。

Shell 管理 Home/Game。Game 的固定 QObject 子对象为 Board/Status。进入 Paused 时通过 IoC 创建 Pause，进入 GameOver/Won 时创建 Result，由 Game 的单项 Conductor 接管。Running/Ready 时调用 `activateItem(nullptr)`，框架关闭并回收旧覆盖层。覆盖层创建时读取暂停文案或结算数据，作为常量属性提供给 QML。

ViewHost 按活动项装配对应 View。每个业务 View 只有一个 `required property XxxViewModel viewModel`，父 View 用框架 ViewHost 装配子 VM。首页和游戏页通过框架逻辑父级 parentViewModel() 调用 Shell 的导航方法。Pause 和 Result 同样通过 parentViewModel() 调用所属 Game 的操作。

### 3.2 Bootstrapper 与框架 IoC

main 设置应用身份 soapgu / QtSnakeLab，创建并加载 SettingsService，再创建计时源、会话服务和 AppBootstrapper。QSettingsStore、SettingsService、QtTickSource、GameSessionService 按依赖顺序构造，由入口持有至 Bootstrapper 销毁。读取失败按设置服务既有契约继续启动。

`AppBootstrapper::configure()` 设置 Basic 样式，登记业务视图搜索根并安装应用 Provider。根工厂保持无参，业务模型仍通过构造注入取得同一个窗口服务。

```cpp
bool AppBootstrapper::configure()
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    return ViewLocator::addSearchRoot({
               QUrl(QStringLiteral("qrc:/qt/qml/QtSnakeLab/")), QStringLiteral("snake")})
        && IoCAdapter::Configure(*this, m_session, m_settings)
        && registerRootFactory<ShellViewModel>([] {
               return IoC::Create<ShellViewModel>();
           });
}
```

框架提供 `IoC`。装配头中的全局 `IoCAdapter` 继承 `ApplicationIoC<snake::makeApplicationProvider>`。它的 `Configure` 方法接收启动器、会话服务和设置服务，并将参数转交给框架的 `IoC::Configure`。工厂使用具名 `ApplicationInjector`，保证各源文件推导出同一 Provider 类型。搜索根注册、Provider 安装或根工厂登记失败时直接返回 false。配置阶段仅组装绑定和登记回调。配置成功后，框架在 GUI 线程绑定 Provider、通过 `resolve<IWindowManager>()` 取得窗口服务并冻结视图定位配置。随后 `onStartup()` 调用 `displayRootViewFor<ShellViewModel>()`，由框架执行无参工厂，将返回的 `std::unique_ptr<ShellViewModel>` 移交给窗口服务。主窗口独占 Shell，框架负责根 View 的类型化注入、激活与显示。Shell View 为 ApplicationWindow，子 View 为 Item/FocusScope。

应用的 `InstanceProvider<Injector>` 移入唯一的 Boost.Ext.DI 注入器。其绑定借用入口的 GameSessionService 与 SettingsService，并保存一个显式构造的 `std::shared_ptr<IWindowManager>`（实际对象为无 QObject 父对象、在 GUI 线程创建的框架 WindowManager）。Bootstrapper 从 Provider 取得该对象，Home/Difficulty/Game/Board 通过构造注入取得同一对象。会话、设置和窗口服务按应用运行共享，八个业务 VM 均以 `unique_ptr` 构造并转交所有权。

Shell 在开局时直接调用 `IoC::Create<GameViewModel>()`。同一 Provider 在构造 Game 时创建 Board 和 Status。Game 在暂停或结算时通过 IoC 创建 Pause 或 Result。外部 `ctor_traits` 声明实际构造依赖，`SnakeBoostDI` 是调用该 IoC 接口的目标及相关测试的私有依赖。

### 3.3 开始、返回与释放

当前实现已支持开局和终局返回。Game View 已显示棋盘、局内状态、暂停和结算覆盖层。未结束局的重开和返回通过框架内置确认窗口执行。

1. 启动只创建 Shell/Home/Difficulty。Shell 登记并选择 Home，框架显示根窗口时激活 Shell，再由集合基类传播到 Home。
2. Home.startGame 通过 parentViewModel() 调用 Shell.startGame。Shell 检查首页仍活动、会话 Ready、窗口服务不忙且无 Game 或在途开始，用作用域标记拒绝重复请求。Shell 通过 IoC 创建并初始化候选，`addItem(std::move(candidate))` 成功接管但不选中，再调用 Game.beginSession，开始成功才选择 Game。创建返回空或抛异常时记录诊断并保留首页与 Ready 状态，异常在 C++ 意图处理边界收敛。接管或开始失败同样保留首页，已接管候选通过 closeItem 清理，未接管候选由 unique_ptr 释放。
3. 框架 `activateItem`、`deactivateItem`、`closeItem` 为 void 请求，不能按旧 bool 返回值判断成功。使用 activeItem、activationProcessed、成员与生命周期通知确认结果；不得在通知或生命周期钩子中重入修改集合。激活失败时，在同步激活调用结束后记录诊断、回滚会话并关闭候选。
4. 返回用例成功清理到 Ready 后，Game 通过 parentViewModel() 调用 Shell.returnFromGame(this)。Shell 只接受当前活动 Game 的返回请求，选择 Home，再对旧 Game 调用 closeItem；默认关闭策略允许业务页面关闭，本项目不添加第二轮离页确认。清除当前 Game 访问指针后不复用旧对象，由框架延后回收。
5. 暂停、结算、再玩保留同一 Game 及其子 VM。成功返回后框架协调旧 View 卸载、成员退出和 VM 延迟回收；再次开始创建新 Game。切回 Home 会重建 Home View，其 Difficulty VM 和设置数据仍保留。

集合项交给框架 unique_ptr 接管；Home 的 Difficulty、Game 的 Board/Status、Board 的模型通过 QObject 父树持有，转交后不再由 unique_ptr 同时管理。框架负责 Conductor 成员的 CppOwnership 与逻辑 Parent；固定子对象的 QObject parent 不等于逻辑 Parent。业务只保存必要的 QPointer/借用引用，不自建回收协调器。

正常退出时，窗口服务结束在途弹窗并停用根模型，Bootstrapper 调用 `onExit()`。事件循环返回后，窗口服务释放主窗口，先销毁 View，再销毁 Shell。Bootstrapper 随后清空根工厂、解绑 IoC 并释放窗口服务引用和 Provider。若根 View 加载失败，窗口服务会提前回收未展示的模型，退出钩子不能假定 Shell 仍然存在。已关闭子页可能已由框架提前回收。入口在 Bootstrapper 销毁后依次销毁会话、计时源、SettingsService 和存储。会话析构取消计时，放弃局不结算。全部协作在 GUI 线程。

## 4. 规则、会话与设置

### 4.1 规则核心与单次计时

SnakeGame 为无 Qt 依赖的普通 C++，唯一保存蛇、食物、方向、分数及规则结束原因，提供初始化、清理、请求转向、单步和值快照。BoardCellModel 只投影快照，不判断碰撞或计分。

GameSessionService 唯一持有核心，管理 Ready/Running/Paused/GameOver/Won，借用 ITickSource 和 SettingsService。ITickSource 提供 arm(delayMs)、disarm、armed、timeout；QtTickSource 使用单次 QTimer、Qt::PreciseTimer，超时先清除 armed 再同步通知一次。开始、继续和一次合法移动完成后安排完整间隔；暂停、重开、返回、终局取消旧调度，不累计或补执行积压。测试使用 ManualTickSource，不靠真实等待证明正确。

默认构造的 SnakeGame 持有自己的 mt19937，由 std::random_device 提供种子，并用均匀整数分布从 [0,n) 选择空格索引。测试可以传入 RandomIndex 回调，按空格数 n 返回固定索引。空格按行优先枚举，满格不再调用随机函数。

### 4.2 设置服务、存储与精确通知

SettingsService 是 QObject 应用服务，借用 ISettingsStore，唯一持有 SettingsRecord、启动加载标记和内部未保存标记。它不注册为 QML 服务；ViewModel 只读取与订阅，合法设置修改和终局成绩更新仍由会话发起。DI 将同一个 SettingsService 直接注入 Difficulty、GameStatus、Result；Shell/Home/Game 的构造函数不再接收或转交该服务，只接收自身直接使用的服务与所需子 VM。

| 边界 | 职责 | 公开能力 |
| --- | --- | --- |
| SettingsService | 默认值、业务校验、唯一内存记录、最高分取 max、保存组织与变化通知 | load、records、selectedDifficulty、highScore、setSelectedDifficulty、recordScore，以及两类精确信号 |
| ISettingsStore | 加载可解码字段、保存完整记录 | SettingsLoadResult load、bool save；无应用缓存、业务修改方法或通知 |
| QSettingsStore | 类型解码、序列化、QSettings 身份/键名与实际读写 | 生产和隔离 INI 两种构造；每次操作创建局部 QSettings |

QSettingsStore 使用 NativeFormat、UserScope，固定身份 soapgu / QtSnakeLab，关闭组织及系统级回退。启动由 SettingsService.load 调用存储读取，完成内存初始化后再创建会话和展示层。[QSettings 官方说明](https://doc.qt.io/qt-6.8/qsettings.html)

| 键 | 持久化有效值 | 服务对缺失或无效值的处理 |
| --- | --- | --- |
| v1/difficulty | easy / normal / hard 字符串 | 使用普通难度 |
| v1/highScores/easy | 0～3970 整数，10 的倍数 | 使用 0 |
| v1/highScores/normal | 同上 | 使用 0 |
| v1/highScores/hard | 同上 | 使用 0 |

存储负责严格解码：缺失或无法解码的字段返回空值，拒绝布尔、小数、非完整整数文本和 int 溢出；难度字符串映射到可选 Difficulty。服务负责业务范围与10分倍数校验，合法字段保留，无效字段独立恢复默认。读取失败仍返回已取得的字段及失败标记，服务使用合法值和默认值继续初始化。首次 load 使用同样的变化判定，重复 load 不覆盖运行记录；加载不主动写盘。

服务先完整提交内存记录，再完成必要保存尝试并发送变化通知，保存失败不回滚内存、不抑制真实数据通知。合法选择难度均尝试全量保存；成绩只在提高最高分或有未保存数据时保存。失败由服务保留内部未保存标记，下一次正常选择难度或终局成绩更新重试完整缓存；成功清除标记。存储仅写四个键并保留其他键，sync 后检查 status，不长期复用错误 QSettings 实例。

| 变化 | 服务信号 | 观察者的处理 |
| --- | --- | --- |
| 所选难度实际改变 | selectedDifficultyChanged() | Difficulty 更新选择、名称、间隔及所选最高分 |
| 某档最高分提高 | highScoreChanged(difficulty) | Difficulty 更新该档最高分；匹配所选难度时更新所选最高分 |
| 当前展示难度最高分提高 | 同上，按难度过滤 | GameStatus 只更新匹配难度的最高分 |
| 当前终局难度最高分提高 | 同上，按终局与难度过滤 | Result 仅在终局且难度匹配时更新最高分 |
| 重复选择、未提高成绩或纯保存重试 | 无数据变化信号 | 不触发额外展示同步 |

服务不提供 recordsChanged 聚合通知；初始化加载时最高分实际改变也使用 highScoreChanged。难度实际变化通过 SettingsService.selectedDifficultyChanged 通知，同档选择和保存重试保持静默。会话通过 stateChanged 通知状态变化，通过 snapshotChanged 通知棋盘快照变化。paused 和 finished 分别驱动暂停与结算覆盖层，finished 在最高分更新后发出。所有通知发出前完整记录已提交，观察者读取其他字段也得到新记录。

服务修改方法的 bool 表示业务请求是否接受，存储 save 的 bool 表示写盘是否成功。读取/修复/保存异常仅内部诊断，无产品提示、故障模拟入口、后台重试或通用事件体系。未结束本局重开、返回或退出不结算，不保存进行中棋盘，不承诺多进程记录合并。

### 4.3 棋盘、转向与推进

坐标零基，`x` 向右、`y` 向下。初始蛇从头到尾为 `(10,10)`、`(9,10)`、`(8,10)`，方向向右，分数 0；按难度设置 240 / 160 / 100 ms，默认普通。长度每增加一格得 10 分，满格长度 400，最高分数 3970；本局间隔不随得分改变。

每周期相对于已提交方向检查请求；同向、反向、无效枚举和已经存在待转向时拒绝，只有第一次有效请求进入待转向槽。待转向只在下一步消费，暂停保留该请求，继续后在下一步应用；重开或返回清除。方向输入仅在运行且没有确认弹窗时有效。

单步先计算目标头格和是否增长，再检查墙及身体。未增长时身体碰撞检查排除即将腾出的尾格；增长时包含尾格。碰撞只记录失败原因和本步尝试的方向，不把越界或重叠的头格写入蛇，食物、分数和蛇格保持最后合法棋盘。合法移动插入新蛇头，未增长则移除尾部；增长则加分并重新生成食物。吃完最后一个空格后进入胜利，不继续生成食物。未初始化或已终局的核心再次推进不产生变化。

### 4.4 会话状态转换

| 当前状态 | 事件或命令 | 目标状态 | 数据、计时与结算 |
| --- | --- | --- | --- |
| `Ready` | 开始 | `Running` | 从所选难度创建新局，安排完整间隔 |
| `Ready` | 选择难度 | `Ready` | 更新设置；保存结果内部处理，不创建游戏 |
| `Running` | 有效转向 | `Running` | 仅记录核心待转向，计时不重置 |
| `Running` | 超时，移动或吃食物 | `Running` | 更新快照，处理完成后安排下一步 |
| `Running` | 暂停或失焦 | `Paused` | 取消调度，保留快照及待转向，记录暂停原因 |
| `Paused` | 继续，且无待确认操作 | `Running` | 清除暂停原因，重新安排完整间隔 |
| `Running / Paused` | 请求重开或返回 | `Paused` | 运行时先暂停；展示层记录确认操作，不结算 |
| `Paused` 且待确认 | 取消 | `Paused` | 清除确认操作，不自动继续 |
| `Paused` 且待确认 | 确认重开 | `Running` | 清除旧局，新局分数 0，安排完整间隔 |
| `Paused` 且待确认 | 确认返回 | `Ready` | 清理棋盘、结束及暂停原因，不结算 |
| `Running` | 撞墙或撞身体 | `GameOver` | 停止计时，更新本难度最高分，结算一次 |
| `Running` | 填满棋盘 | `Won` | 停止计时，无食物，结算一次 |
| `GameOver / Won` | 再玩一次 | `Running` | 无需确认，以所选难度创建新局 |
| `GameOver / Won` | 返回首页 | `Ready` | 无需确认，清理本局 |

未列出的命令拒绝且无副作用；重复暂停、终局超时或重复结算不改变结果。会话不负责弹窗：低层 `restart()` 和 `returnHome()` 只接受暂停或终局，QML 只能通过 GameViewModel 的请求/确认入口调用。终局先提交完整状态、停止调度并标记已结算，再调用 SettingsService.recordScore。保存错误仍保留终局，且同局仅结算一次。同步通知发出时，读取可观察到已提交状态。棋盘初始化失败保留此前状态，推进失败保留棋盘和待转向并重新等待完整间隔。

## 5. 确认窗口、操作与焦点

### 5.1 框架确认窗口与异步结果

Game 持有同一个 `std::shared_ptr<IWindowManager>`。终局重开或返回直接执行。未结束时先锁定交互，Running 时调用 pause(Confirmation)，已暂停则保留原暂停原因。随后创建框架 ConfirmActionViewModel(ConfirmationRequest)，以 `showDialogAsync(std::move(dialog), this, DialogOptions{...})` 请求独立 ApplicationModal 窗口。标题通过 DialogOptions 显式提供。Shell 无弹窗属性或宿主，业务不复制框架确认 View。

返回类型为 `QFuture<DialogResult>`，其中 DialogResult 为 `std::optional<bool>`：true 接受、false 明确取消、空值为 Esc/标题栏关闭/强制取消。只有结果为 true、Game 仍活动且会话仍为 Paused 时执行 restart 或 returnHome；其余保持暂停。展示失败和异常走失败续接，内部诊断并解锁，不恢复运行。

异步回调以 Game 为 QObject 上下文。`m_confirmationPending` 和窗口服务的 `busy()` 共同限制交互。Game 停用时通过 QPointer 引用的确认模型调用 `tryClose()`，由结果回调解除交互限制。确认返回时先解除限制再导航，避免访问已关闭页面。请求者销毁时框架负责关闭弹窗。

模态窗口和业务锁共同隔离输入。独立确认窗口导致主窗失焦时，Game 已暂停，不覆盖暂停原因；回到主窗不自动继续。取消/无结果保持暂停，默认取消焦点、Tab 循环和确认窗口内输入由框架负责。主页面目标焦点由业务 QML 根据最新状态恢复，不能只依赖框架恢复的旧按钮。

### 5.2 显式操作绑定与业务状态流

按钮使用原生 Button，`enabled: root.viewModel !== null && root.viewModel.canRestartGame`，`onClicked: { if (root.viewModel) root.viewModel.restartGame() }`。canXxx 是业务可用属性，不是框架按名称推导的守卫；属性 NOTIFY 驱动绑定，VM 方法和会话仍检查条件和参数。

转向链路为 BoardView 的 Keys → Board.turn(int) → 会话 → 核心暂存方向 → 下一次超时提交 → BoardCellModel/Status 通知 → QML 刷新。暂停链路为 Game 操作 → 会话 paused → Game 创建 Pause → ViewHost 装配覆盖层。继续、再玩和返回通过 stateChanged 清空旧覆盖层。终局先提交事实并标记结算一次，再更新 SettingsService；Result 读取最终事实和对应难度成绩。

每个 VM 同步完整展示缓存后发送实际变化通知，BoardCellModel 提交全部格子再通知变化区间。方向请求未提交时不提前更新蛇头方向；吃食物时不提前保存最高分。QML 不操作会话、存储或核心，不承担同级 VM 的业务信号转接。

### 5.3 QML 页面与输入

页面区域和 ViewHost 绑定位置见[源码结构设计中的四张页面装配图](贪吃蛇Qt源码结构设计.md#61-页面装配示意)：首页、游戏页、暂停/结算及框架独立模态确认窗口。图片是目标设计示意，具体接口与生命周期仍以正文契约为准。

| 业务 View | VM 与职责 | 装配与输入 |
| --- | --- | --- |
| ShellView.qml | Shell：根窗口、页面选择、失焦转发 | 框架 ViewHost 绑定 Shell.activeItem；onActiveChanged 失焦时显式调用 windowDeactivated |
| HomeView.qml | Home：开始意图 | ViewHost 装配 Difficulty，开始按钮直接调用 startGame |
| DifficultyView.qml | Difficulty：三档选择、间隔、最高分 | selectDifficulty(int)，只在首页活动、Ready、服务不忙时可用 |
| GameView.qml | Game：Board/Status 和 Pause/Result 选择 | 三个 ViewHost 绑定 board/status/activeItem；处理空格/Esc |
| BoardView.qml | Board：400 格、方向与棋盘的无障碍名称 | Grid/Repeater，方向/WASD 转 turn(int) |
| GameStatusView.qml | GameStatus：分数、长度、难度、间隔、最高分 | 只读属性与精确通知 |
| PauseView.qml | Pause：暂停提示、继续、重开与返回 | 通过逻辑父级调用 Game 的操作入口 |
| ResultView.qml | Result：胜负、成绩、再玩与返回 | 通过逻辑父级调用 Game 的再玩或返回操作 |

业务模块导入 QtSnakeLab 1.0 与 Caliburn.Micro.Qt 1.0。Theme 为业务样式单例；按钮、格子 delegate 不新增业务 VM。所有可空 VM 的表达式与事件处理器保护 null，页面替换后不捕获旧 VM 或旧控件。

Keys 使用 AfterItem 优先级，忽略自动重复、已消费事件和不匹配的修饰键；识别且操作可用后才执行并消费。方向键/WASD 由 Board 输入区域处理，未消费的空格/Esc 沿焦点路径交给 Game；按钮已经消费的空格不再暂停。暂停/结算的焦点仍位于 Game 子树，底层方向输入由 canTurn 拒绝。

ViewHost 提供 FocusScope 和加载，不自动驱动 VM 生命周期，也没有业务默认焦点恢复协议。业务 View 暴露只读 defaultFocusItem 并在 View 装配完成、状态切换和确认结束时处理焦点：开始/继续/重开到棋盘，暂停/取消确认到继续按钮，终局到再玩，返回到首页开始；只在所属窗口活动时请求焦点，失焦不抢焦点。具体装配用宿主 itemChanged/组件完成事件和状态属性通知，不向 VM 传入 Item。

初始窗口 1280 × 800，验收 800 × 600 和 1280 × 800；内容宽度小于 700 时改为上下布局，必要时纵向滚动，无横向溢出。棋盘正方形，暂停/结算覆盖棋盘；确认使用独立原生模态窗口。棋盘提供中文无障碍名称。

## 6. 实施顺序与验收

| 步骤 | 实施内容 | 验收条件 |
| --- | --- | --- |
| 工程与框架接入（已实现） | CMake、固定框架版本、业务静态模块、AppBootstrapper、Provider、最小 Shell/Home、预设和基础 CI | 框架示例/测试关闭，核对静态插件、资源、窗口服务身份、typed 注入、根启动、View/VM 回收与 IoC 解绑 |
| 规则核心（已实现） | 值类型、SnakeGame、固定随机输入及测试 | 初始化、转向限制、增长、碰撞、尾格、食物、满格与终局重复推进；规则库不链接 Qt |
| 会话与设置（已实现） | 单次计时、SettingsService、QSettingsStore、会话与替身 | 五状态、取消调度、暂停恢复、结算一次、精确通知、严格解码和保存失败恢复；测试隔离用户设置 |
| 业务装配与首页难度（已实现） | 在入口创建并加载设置服务，装配计时源、会话和 Provider。接入现有 Shell/Home 与新增的 Difficulty VM、View。 | 启动只装配 Shell、Home 和 Difficulty。首页能切换三档难度、显示对应最高分，重启后恢复所选难度。框架与业务使用同一窗口服务。 |
| 开局与页面导航（已实现） | 接通 Home 的开始操作、Shell 通过 IoC 按需创建 Game，以及最小 Game VM/View。先创建并接管 Game，再启动会话，成功后显示游戏页。 | 开始时才创建 Game。创建、接管或开局失败时保留首页和 `Ready` 状态，可再次开始。通过集成测试验证基本返回、旧页面回收以及再次开始创建新实例。 |
| 棋盘、局内状态与方向输入（已实现） | 接入 Board、GameStatus 和 `BoardCellModel`，显示蛇、食物、本局分数与最高分，接通方向键和 WASD。 | 400 格模型随真实会话更新，覆盖移动、吃食物、计分和模型变化通知。方向输入遵循现有转向限制。 |
| 暂停与结算覆盖层（已实现） | 接入 Pause、Result，由 Game 根据会话状态选择覆盖层。接通暂停、继续与终局后的再玩和返回。 | 运行时覆盖层为空，暂停和终局各显示对应 View。暂停、继续和再玩保留同一 Game，终局返回首页后再次开始创建新 Game。 |
| 完整交互与释放（已实现） | 接入未结束局重开或返回时的内置模态确认、交互锁、焦点与主题。 | 验证接受、取消、空结果和异常，验证重复请求被拒绝、停用关闭弹窗和重新激活后可再次确认。确认返回后先释放 View，再回收 VM，下次开始创建新 Game。 |
| 跨平台交付 | macOS/通用 Linux CI、麒麟原生构建、GUI 与分发记录 | 实际窗口、键盘、模态、失焦、高 DPI、重启设置和脱离构建目录启动；通用 Linux 不替代麒麟验收 |

工程基础已加入中文项目规则、贡献说明、变更记录、忽略文件和 MIT 许可证。Qt Test 已接入 CTest，用生产 Bootstrapper 和真实静态 QML 模块验证接入。Qt Quick Test 随业务交互加入，使用真实业务 VM 和可控依赖。

macOS 规划 .app 与 Qt QML 部署脚本；麒麟规划原生构建应用目录包，核对 Qt 动态库、QML 模块、平台插件、qt.conf 和系统依赖。每个平台独立构建目录，公共预设不含个人路径。分发产物均待制作和验证。

每步实施前复核[源码结构设计](贪吃蛇Qt源码结构设计.md)，实施后按代码和证据更新状态。离屏自动测试不替代真实焦点、原生模态窗口及平台 GUI 验收。历史网页检查与旧仓库外 DI 概念验证不证明本次框架接入已经通过。

### 工程与框架接入验收记录

2026-11-24 在 macOS 27.2.1 arm64 使用 Qt 6.8.3、CMake 3.22.1 和 Ninja 验证。默认 FetchContent 与本地源码覆盖均使用框架提交 `5fe14bf76a459eaf0f14ae8c6944fa67806063d4`。两个独立构建目录均通过配置、构建、`all_qmllint` 和两项 CTest。两项测试覆盖真实 Shell/Home 启动、关闭释放及根视图缺失时的失败清理。

打开构建得到的 macOS `.app`，确认中文首页渲染和退出按钮关闭进程。使用 Cocoa 平台运行同一套启动集成测试，确认原生初始窗口可渲染，缩至 800 × 600 后仍可渲染并通过退出按钮关闭。初始配置为 1280 × 800，本机窗口管理器按当前屏幕工作区限制了实际初始高度。

macOS 与通用 Linux 的 GitHub Actions 工作流已定义，远端运行结果待验证。麒麟原生 GUI 和分发验收在跨平台交付阶段进行。

#### 2026-12-22 框架升级至 v1.5.0

本机 macOS arm64、Qt 6.8.3，使用 debug 预设和全新构建目录。FetchContent 本地源码覆盖为空，从 GitHub 的 `v1.5.0` 检出 `f79a2e118ce85470c9e4ff6608f0ef8528a65d2d`。全量构建、`all_qmllint` 与 6 项 CTest 通过，覆盖正常启动、失败退出及解绑。集成测试按 `NotBound` 判断解绑。远端结果以[本次提交对应的 CI 运行](https://github.com/soapgu/qt-snake-lab/actions/workflows/ci.yml)为准。本轮未进行实机交互验收。

#### 2026-12-20 框架升级至 v1.4.0

在 macOS arm64、Qt 6.8.3 下使用 `debug` 预设重新配置。FetchContent 未设置本地源码覆盖，实际检出 `v1.4.0`（`d4d0500`）。清理后全量构建、`all_qmllint` 和 6 项 CTest 全部通过。生成的 QML 类型信息将 ShellViewModel 的基类识别为 `ConductorCollectionOneActiveBase`，构建时不再报告模板基类无法识别。

另用原生 Cocoa 平台运行集成测试，开局、重开与返回确认、页面回收、退出释放和重启恢复均通过。缺失根视图用例验证了启动失败后的窗口清理与 IoC 解绑。此次未运行远端 CI、麒麟实机和分发验收。

### 规则核心验收记录

2026-12-07 在 macOS 27.2.1 arm64 使用 Qt 6.8.3 验证，`debug` 构建、`all_qmllint` 和全部 3 项 CTest 通过。规则测试包含 10 个用例，覆盖默认随机源、初始状态、转向、食物与计分、碰撞、尾格、满格胜利、终局与重置，以及随机回调失败后的状态一致性。领域源码另使用 Clang 以 C++17 和标准库独立通过语法检查。

本阶段的远端 CI 结果待验证。会话、设置及 Qt 游戏界面由后续阶段交付。

### 会话与设置验收记录

2026-12-07 在 macOS 27.2.1 arm64、Qt 6.8.3 下通过 `debug` 构建、`all_qmllint` 和全部 6 项 CTest。新增会话、设置服务和 QSettings 存储测试。会话测试使用手动计时验证五种状态和取消行为，并从初始棋盘推进到 3970 分胜利，核对终局只结算一次。真实 QTimer 测试覆盖取消、替换和单次触发。设置测试使用内存替身与临时 INI 文件，覆盖保存失败重试、严格解码、精确通知和跨实例恢复。

该阶段验证了会话与设置库，远端 CI 结果待验证。

### 业务装配与首页难度验收记录

在 macOS arm64、Qt 6.8.3 上通过 Debug 构建、`all_qmllint` 和全部 6 项 CTest。首页集成测试在离屏和 Cocoa 下通过。测试通过键盘切换三档难度并核对对应最高分、共享窗口服务、Difficulty View 的 typed 注入和对象释放。测试关闭后使用同一份临时 INI 启动新进程，核对选中难度和成绩恢复。

该阶段的远端 CI 结果待验证。

### 开局与页面导航验收记录

2026-12-10 在 macOS arm64、Qt 6.8.3 下通过 Debug 构建、`all_qmllint` 和全部 6 项 CTest。框架集成测试经实际 QML 按钮开始与返回，使用手动计时推进到终局，验证启动无 Game、游戏 View 先于 Game VM 释放、保留 Home 和 Difficulty、再次开始创建新 Game。集成测试通过真实 IoC 创建 Game，并覆盖会话初始化失败后留在首页且可重试。

本阶段的远端 CI 结果待验证。

### 棋盘、局内状态与方向输入验收记录

2026-12-10 在 macOS arm64、Qt 6.8.3 下通过 Debug 构建、`all_qmllint` 和全部 6 项 CTest。离屏和原生 Cocoa 集成测试验证真实 QML 棋盘的焦点、方向键和 WASD 输入、吃食物加分、蛇身增长、分档最高分显示及终局返回。400 行模型通过 QAbstractItemModelTester 验证，并检查变化范围、cellType 角色和普通移动时无模型重置。输入测试覆盖自动重复、修饰键、无效方向、反向请求和同一步多次转向。

该阶段的远端 CI 与麒麟原生 GUI 结果待验证。

### 暂停与结算覆盖层验收记录

2026-12-10 在 macOS arm64、Qt 6.8.3 下通过 Debug 构建、`all_qmllint`、全部 6 项 CTest 和原生 Cocoa 集成测试。测试验证运行时覆盖层为空，按钮和快捷键可暂停及继续，暂停期间计时停止。真实会话推进到撞墙和满格，验证覆盖层的胜负、原因和成绩，以及再玩保留 Game、返回时释放旧 Game、重新开局创建新页面。验证了棋盘、继续和再玩按钮的焦点转移。单项 Conductor 重构后已在同一环境复验。集成测试用 QPointer 确认继续或再玩后旧覆盖层被回收，并验证下一次暂停或结算能重新装配。

### 完整交互与释放验收记录

2026-12-10 在 macOS arm64、Qt 6.8.3 下通过 Debug 构建、`all_qmllint`、全部 6 项 CTest 和原生 Cocoa 集成测试。覆盖确认接受、取消、Esc 空结果、展示失败、重复请求隔离和停用关闭确认。检查弹窗默认焦点和 Tab 循环、主窗焦点恢复、失焦暂停逻辑，以及返回后先释放 Game View 再回收 Game 模型。远端 CI 与麒麟原生 GUI 结果待验证。

## 7. 本次文档依据与后续核对

设计依据框架 `v1.5.0`（`f79a2e118ce85470c9e4ff6608f0ef8528a65d2d`）的公开头文件与 Bootstrapper 实现。独立消费示例用于校对静态模块、资源与根窗口接入，IoC 契约以该版本的公开接口和框架实现为准。

进一步查阅框架的[下游接入](https://github.com/soapgu/caliburn-micro-qt/blob/v1.5.0/docs/下游接入.md)、[Bootstrapper](https://github.com/soapgu/caliburn-micro-qt/blob/v1.5.0/docs/Bootstrapper.md)、[Conductor](https://github.com/soapgu/caliburn-micro-qt/blob/v1.5.0/docs/Conductor.md)、[视图定位](https://github.com/soapgu/caliburn-micro-qt/blob/v1.5.0/docs/ViewLocator.md)、[窗口管理](https://github.com/soapgu/caliburn-micro-qt/blob/v1.5.0/docs/WindowManager.md)、[IoC 公开头文件](https://github.com/soapgu/caliburn-micro-qt/blob/v1.5.0/modules/Caliburn/Micro/Qt/include/CaliburnMicroQt/IoC.h)和[独立消费工程](https://github.com/soapgu/caliburn-micro-qt/tree/v1.5.0/examples/standalone)。升级框架后重新核对公开接口与业务集成结果。
