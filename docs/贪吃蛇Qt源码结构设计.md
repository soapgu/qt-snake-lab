# 贪吃蛇 Qt 源码结构设计

## 1. 文档用途与状态

本文维护目标文件、业务接口、通知、依赖和所有权；[Qt 实现方案](贪吃蛇Qt实现方案.md)维护接入步骤、行为与验收；[交互原型说明](贪吃蛇交互原型说明.md)保留原型事实和历史检查记录。

**2026-11-24 修订。** 采用 Caliburn.Micro.Qt `v1.2.0` 的 IoC 接入。框架 Bootstrapper 管理一个应用 Provider，业务构造注入由 Boost.Ext.DI 完成。阶段 3 已建立 Qt/CMake 工程、Shell/Home 与框架集成测试。阶段 4 已实现领域规则核心、会话、设置及测试。业务展示层接口仍为首版设计。

FetchContent 默认固定 `v1.2.0`，对应提交 `5fe14bf76a459eaf0f14ae8c6944fa67806063d4`。当前项目仍处于设计阶段。

## 2. 目标目录与模块

```text
qt-snake-lab/
├── README.md
├── docs/                              # 已有三份文档，后续再加验收记录
├── prototype/                         # 已有网页原型，保持独立
├── src/
│   ├── app/                           # main、AppBootstrapper、Provider 与构造注入
│   ├── domain/                        # 无 Qt 的值类型与 SnakeGame
│   ├── application/                   # 会话、设置服务、单次计时和读写接口
│   ├── infrastructure/                # QtTickSource、QSettingsStore
│   └── viewmodels/                    # 八个业务 VM、棋盘模型、枚举桥接
├── qml/
│   ├── views/                         # 八个业务 View
│   └── theme/Theme.qml                # 业务样式单例
├── third_party/boost-di/               # 固定 v1.3.2 单头文件和许可证
├── tests/
│   ├── cpp/                           # 规则、会话、设置、装配与业务接入
│   ├── support/                       # 手动计时、内存存储、窗口服务替身
│   └── qml/                           # 业务页面、按键、焦点与真实框架接入
├── scripts/                           # 后续构建/验收辅助
├── .github/workflows/                 # 后续 CI
├── CMakeLists.txt
└── CMakePresets.json
```

没有项目内 `src/viewmodels/mvvm/`、`qml/mvvm/` 或复制的框架源码。FetchContent 默认下载到构建目录 `_deps`；本地联调用 `FETCHCONTENT_SOURCE_DIR_CALIBURNMICROQT` 覆盖，不把个人绝对路径提交到预设。完整声明见[实现方案的接入章节](贪吃蛇Qt实现方案.md#21-fetchcontent-与模块链接)。

| 目标 | 职责与依赖 |
| --- | --- |
| SnakeDomain | 无 Qt 的静态规则库；领域头不引用 QObject、QML 或框架 |
| SnakeApplication | 会话、SettingsService、应用值类型及接口；链接领域库和 Qt Core |
| SnakeInfrastructure | 单次 QTimer 与 QSettings 实现；链接应用层和 Qt Core |
| QtSnakeLabModule | 静态 QML 模块 QtSnakeLab 1.0；业务 VM、模型、枚举桥接、View 与主题；公开链接 Caliburn::MicroQt 与业务应用层 |
| SnakeComposition | AppBootstrapper、业务 Provider 与构造绑定；链接业务模块，私有依赖 SnakeBoostDI |
| SnakeBoostDI | 业务自有 INTERFACE 目标，仅暴露固定 DI 头文件；不依赖框架示例目标 |
| QtSnakeLabApp | 普通 add_executable、main 与静态插件导入；链接装配/基础设施、QtSnakeLabModule 和 QtSnakeLabModuleplugin |

业务模块声明 `CLASS_NAME QtSnakeLabModulePlugin`、`RESOURCE_PREFIX /qt/qml`、`DEPENDENCIES TARGET CaliburnMicroQt`；入口显式导入框架和业务静态插件。测试复用同一业务实现，不复制业务源码，不构建框架仓库的示例/测试。

## 3. 业务文件

阶段 3 已实现入口、AppBootstrapper、ApplicationInstanceProvider、Shell/Home VM 和两份对应 QML。阶段 4 已实现领域值类型、SnakeGame、会话、设置、Qt 计时和存储。表中其余文件为后续目标，配对 .h/.cpp 在同一行列出。

### 3.1 QML View 与主题

| 文件 | 职责 |
| --- | --- |
| `qml/views/ShellView.qml` | ApplicationWindow；单 typed Shell VM、活动页面 ViewHost、窗口失焦转发，无弹窗宿主 |
| `qml/views/HomeView.qml` | Home VM、Difficulty 的 ViewHost、开始按钮及默认开始焦点 |
| `qml/views/DifficultyView.qml` | 三档选择、间隔和最高分，显式调用 selectDifficulty |
| `qml/views/GameView.qml` | Game VM、Board/Status/activeItem 的三个框架 ViewHost、游戏操作与空格/Esc |
| `qml/views/BoardView.qml` | Board VM、400 格 Grid/Repeater、方向/WASD、棋盘焦点及无障碍说明 |
| `qml/views/GameStatusView.qml` | GameStatus VM，只读分数、长度、难度、间隔与最高分 |
| `qml/views/PauseView.qml` | Pause VM、原因及继续/重开/返回按钮，默认继续焦点 |
| `qml/views/ResultView.qml` | Result VM、失败/胜利和成绩、再玩/返回按钮，默认再玩焦点 |
| `qml/theme/Theme.qml` | 模块内 QML 单例，统一颜色、间距、字号和视觉尺寸 |

框架提供确认 VM/View，业务不再新增第九对 ConfirmAction 文件。每个业务 View 使用 `required property XxxViewModel viewModel`，纯按钮/样式/格子 delegate 不要求单独 VM。Shell 直接作为根窗口加载，不能放进只接受 Item 的 ViewHost。

### 3.2 入口、Bootstrapper 与实例提供器

| 文件 | 职责 |
| --- | --- |
| `src/app/main.cpp` | QGuiApplication、静态插件导入、应用身份、运行依赖的 RAII、AppBootstrapper.run |
| `src/app/AppBootstrapper.h/.cpp` | 派生框架 BootstrapperBase，configure 添加搜索根、安装 Provider、显式登记根工厂，onStartup 显示 Shell |
| `src/app/ApplicationInstanceProvider.h` | 装配私有头，定义注入器绑定、具体 Provider 与 IoC 别名，提供无捕获 Game 创建回调 |
| `src/app/ViewModelInjectionTraits.h` | 八个业务 VM 外部 ctor_traits，排除 QObject parent，仅装配与相关测试使用 |

### 3.3 领域、应用与基础设施

| 文件 | 职责 |
| --- | --- |
| `src/domain/GameTypes.h` | Cell、规则枚举、快照与单步结果，普通 C++ |
| `src/domain/SnakeGame.h/.cpp` | 初始化、清理、转向、单步、增长、碰撞、食物与胜利，唯一保存规则数据 |
| `src/application/GameSessionTypes.h` | 五种会话状态及暂停原因，不依赖 QML |
| `src/application/SettingsTypes.h` | 完整设置记录、可选解码字段和读取结果 |
| `src/application/ITickSource.h` | QObject 抽象单次计时，安排/取消/timeout |
| `src/application/ISettingsStore.h` | 普通 C++ load/save 接口，无缓存、业务修改或通知 |
| `src/application/SettingsService.h/.cpp` | 唯一设置记录、默认值与业务校验、最高分、未保存标记和两类精确信号 |
| `src/application/GameSessionService.h/.cpp` | 唯一核心、状态与难度、计时驱动及终局结算一次 |
| `src/infrastructure/QtTickSource.h/.cpp` | QTimer 单次实现，不推进游戏 |
| `src/infrastructure/QSettingsStore.h/.cpp` | 严格解码、四键读写、生产身份或隔离 INI 路径，无 QObject 父参数 |

### 3.4 业务展示层

| 文件 | 职责 |
| --- | --- |
| `src/viewmodels/GameEnumsQml.h` | GameEnums 注册及领域/会话枚举逐值桥接 |
| `src/viewmodels/ShellViewModel.h/.cpp` | 框架集合型 Conductor，定义并持有类型化 Game 创建回调，管理常驻 Home、按需 Game 与窗口失焦转发 |
| `src/viewmodels/HomeViewModel.h/.cpp` | Screen、Difficulty 子项、开始意图与首页条件 |
| `src/viewmodels/DifficultyViewModel.h/.cpp` | 所选难度、间隔/成绩、精确设置通知、选择操作 |
| `src/viewmodels/GameViewModel.h/.cpp` | 框架集合型 Conductor、固定 Board/Status、Pause/Result 选择、会话操作和异步确认 |
| `src/viewmodels/BoardViewModel.h/.cpp` | 快照投影、模型与方向/中文说明、转向条件和参数校验 |
| `src/viewmodels/GameStatusViewModel.h/.cpp` | 会话统计与按难度过滤的最高分通知 |
| `src/viewmodels/PauseViewModel.h/.cpp` | 暂停事实和操作意图，无同级 VM 调用 |
| `src/viewmodels/ResultViewModel.h/.cpp` | 终局事实、匹配难度成绩与再玩/返回意图 |
| `src/viewmodels/BoardCellModel.h/.cpp` | 固定 400 行列表模型，提交全部投影后通知变化格子 |

## 4. 业务关键契约

业务类型位于 snake 命名空间。恒定子对象使用 CONSTANT，动态只读属性使用 Q_PROPERTY/READ/NOTIFY，完整状态提交后只通知实际变化。QML 显式调用 Q_INVOKABLE；装配和生命周期由 C++ 处理。

### 4.1 值类型与枚举

| 对象 | 目标关键契约 | 输入、输出与所有权 |
| --- | --- | --- |
| `Cell` | `int x`、`int y`；相等比较 | 零基坐标，合法棋盘范围 0～19；无 QObject |
| `Direction / Difficulty` | `Up, Down, Left, Right` / `Easy, Normal, Hard` | 普通 C++ `enum class`；无效枚举输入拒绝 |
| `EndReason / StepOutcome` | `None, WallCollision, SelfCollision, BoardFilled` / `NoChange, Moved, Ate, Lost, Won` | EndReason 为规则终局事实；NoChange 用于未初始化或已终局推进 |
| `GameSnapshot` | `int width=20, height=20`；`std::vector<Cell> snake`（头到尾）；`Direction direction=Right`；`std::optional<Cell> food`；`int score=0`；`EndReason endReason=None` | 值类型；空蛇表示未初始化/已清理，满格终局无食物；不含会话或弹窗状态 |
| `StepResult` | `StepOutcome outcome`、`EndReason endReason` | 单步结果；碰撞不提交非法蛇格，终局后 NoChange 保留结束原因 |
| `SessionState / PauseReason` | `Ready, Running, Paused, GameOver, Won` / `None, User, WindowInactive, Confirmation` | 属于应用层；暂停原因不会进入规则核心 |
| `SettingsRecord` | `Difficulty selectedDifficulty=Normal`；`std::array<int, 3> highScores{0,0,0}` | 数组明确按 Easy、Normal、Hard 排列；由 SettingsService 持有唯一可修改记录，读取返回副本 |
| `SettingsLoadResult` | `std::optional<Difficulty> selectedDifficulty`；`std::array<std::optional<int>,3> highScores{}`；`bool success=true` | 无 Qt 的值类型；最高分数组按 Easy/Normal/Hard 排列；缺失/无法解码字段为空，读盘失败 success=false 但保留已取得字段；成功缺省读取允许全部为空 |
| `GameEnumsQml` | QObject；`QML_NAMED_ELEMENT(GameEnums)`、`QML_UNCREATABLE`；各嵌套枚举使用 `Q_ENUM` | 领域/会话枚举与桥接枚举逐值映射，不依赖整数值巧合；不持有业务数据 |

桥接采用嵌套 enum class：State、Direction、Difficulty、EndReason、PauseReason、CellType；CellType 为 Empty/Head/Body/Food。声明 Q_CLASSINFO("RegisterEnumClassesUnscoped", "false")，QML 使用 GameEnums.State.Running 等带枚举名常量；VM 声明 RegisterEnumsFromRelatedTypes=false，普通 C++ 层不包含桥接头文件。QML 操作 int 参数严格校验再转领域枚举，不依赖枚举整数值巧合。[Qt 枚举说明](https://doc.qt.io/qt-6.8/qtqml-cppintegration-data.html)

### 4.2 规则核心（已实现）

| 对象 | 目标关键契约 | 输入、输出与前置条件 |
| --- | --- | --- |
| `SnakeGame` | `SnakeGame()`、`explicit SnakeGame(RandomIndex randomIndex)`，其中 `RandomIndex = std::function<std::size_t(std::size_t)>` | 默认构造使用实例自有的 mt19937 和均匀整数分布。自定义回调接收 n>0 并返回 [0,n) 索引，空函数抛出 std::invalid_argument，越界索引抛出 std::out_of_range |
| `SnakeGame` | `void initialize()`、`void clear()` | initialize 创建固定初始蛇并放食物；两者清空待转向及结束原因，clear 返回空蛇快照 |
| `SnakeGame` | `bool requestDirection(Direction direction)` | 活动且非终局时接受第一次有效请求；同向、反向、无效值及待转向已存在返回 false，不消费额外机会 |
| `SnakeGame` | `StepResult step()` | 消费待转向，计算增长/碰撞再提交合法移动；碰撞保存尝试方向但保留合法蛇格、食物及分数；满格返回 Won |
| `SnakeGame` | `GameSnapshot snapshot() const` | 返回值副本，只读事实；不提供可写引用、外部改分或公开载入任意快照的入口 |

核心无 QObject、QTimer 或 QML 依赖。测试用固定 RandomIndex 和仅测试使用的 `SnakeGameTestAccess` 构造尾格、身体碰撞和满格前一刻；访问器通过核心的 friend 声明访问私有状态，不成为产品 API。正常夹具满足食物不占蛇格、分数和长度一致等不变量；“增长时尾格仍参与碰撞”可单独检查碰撞判定范围，不能伪装成食物在尾格的合法游戏状态。

### 4.3 会话服务与计时（已实现）

| 对象 | 目标关键契约 | 输入、输出与前置条件 |
| --- | --- | --- |
| `ITickSource` | QObject 抽象接口；`virtual void arm(int delayMs)=0`、`virtual void disarm()=0`、`virtual bool armed() const=0`；信号 `void timeout()` | arm 仅接受正间隔，替换旧安排；disarm 幂等；超时先清除 armed，再同步发一次信号；旧安排取消后不能补发 |
| `QtTickSource` | `explicit QtTickSource(QObject *parent=nullptr)`；实现上述接口 | 持有单次、PreciseTimer 类型的 QTimer；同 GUI 线程直接连接 timeout，不使用排队连接或累计补步 |
| `GameSessionService` | `GameSessionService(SettingsService &settings, ITickSource &clock, SnakeGame game = SnakeGame{}, QObject *parent=nullptr)` | 引用的服务寿命覆盖会话。会话按值持有唯一 SnakeGame，生产使用默认构造，测试可传入带固定回调的实例。初态 Ready，构造时清空传入核心的棋盘 |
| `GameSessionService` | `SessionState state() const`、`GameSnapshot snapshot() const`、`Difficulty difficulty() const`、`int intervalMs() const`、`EndReason endReason() const`、`PauseReason pauseReason() const` | Ready 的 difficulty 读取 SettingsService 的所选难度，其余读取本局固定难度；intervalMs 按该难度计算；Ready 快照为空，结束/暂停原因为 None |
| `GameSessionService` | `bool start()`、`bool selectDifficulty(Difficulty difficulty)` | 仅 Ready；start 初始化并安排完整间隔；selectDifficulty 校验枚举并调用 SettingsService.setSelectedDifficulty，保存失败仍返回 true（请求已接受）；只有所选难度实际变化才发 sessionChanged，同档保存/重试不发 |
| `GameSessionService` | `bool requestDirection(Direction direction)` | 仅 Running，返回核心是否接受；不重置计时，不在请求时更新已提交方向 |
| `GameSessionService` | `bool pause(PauseReason reason)`、`bool resume()` | pause 仅 Running 且 reason 非 None/无效值；保留待转向并停止计时；resume 仅 Paused，清除暂停原因并等待完整间隔 |
| `GameSessionService` | `bool restart()`、`bool returnHome()` | 仅 Paused/GameOver/Won；restart 清理并按所选难度进入新局；returnHome 清理并回 Ready；不结算放弃的局 |
| `GameSessionService` | 信号 `void sessionChanged()` | 完整会话事实提交后同步发出；转向请求暂存但未提交时不发；调用 SettingsService.recordScore 前已提交终局并设置结算保护 |

未接受命令返回 false，不改变状态、核心、存储或调度。会话内部超时处理不公开为命令，仅接收 ITickSource 信号；非 Running 时忽略。每局开始重置结算保护，终局调用一次 `SettingsService::recordScore()` 后无下一步调度。暂停或清理不提高最高分。同步通知发出时，读取可观察到已提交状态。

**学习重点**：QTimer 是基础设施，会话是用例，SnakeGame 是规则。同一条移动可以由真实计时或手动测试触发；测试无需等待 100～240 ms。取消保证由 ITickSource 契约提供，生产实现与测试替身都必须遵守。

### 4.4 SettingsService、读写接口与精确通知（已实现）

| 类型或成员 | 签名与通知 | 参数、返回及前置条件 |
| --- | --- | --- |
| SettingsService | `explicit SettingsService(ISettingsStore &store, QObject *parent=nullptr)` | QObject 应用服务，借用长于自己的存储；构造时缓存为普通难度/零分，不自动读盘；不注册为 QML 服务 |
| SettingsService | `void load()` | 组合根在会话/VM 构造前调用；首次读取所有字段、校验并完整提交记录后通知实际变化；不主动写盘，重复调用无操作 |
| SettingsService | `SettingsRecord records() const`；`Difficulty selectedDifficulty() const`；`int highScore(Difficulty difficulty) const` | 返回完整记录副本/查询值，无可写引用；非法难度的 highScore 返回 0 |
| SettingsService | `bool setSelectedDifficulty(Difficulty difficulty)` | 仅初始化完成后调用；合法值先提交内存并尝试全量保存，即使同档也可保存；返回请求接受，不受写盘失败影响；无效枚举 false 且无副作用 |
| SettingsService | `bool recordScore(Difficulty difficulty, int score)` | 仅初始化完成后调用；难度合法、分数0～3970且为10倍数；最高分取max，提高记录或有未保存数据时保存，否则不写盘；合法返回true，非法false无副作用 |
| SettingsService | `void selectedDifficultyChanged()`；`void highScoreChanged(Difficulty difficulty)` | 难度实际改变发前者；某档最高分实际改变发后者；不提供聚合通知，重复选择/未提高成绩/纯保存重试不发数据变化信号 |
| ISettingsStore | `virtual ~ISettingsStore()=default`；`virtual SettingsLoadResult load()=0`；`virtual bool save(const SettingsRecord &records)=0` | 普通 C++ 抽象接口；load只解码/读盘，save只序列化/写盘，bool表示持久化成功；无QObject、缓存、业务方法或通知 |
| QSettingsStore | `QSettingsStore()`；`explicit QSettingsStore(const QString &iniFilePath)` | 普通 C++ 实现，生产身份 soapgu / QtSnakeLab、NativeFormat/UserScope；测试仅指定 INI，禁用回退；无QObject父对象参数 |

服务拥有唯一记录、启动加载标记与未保存标记。存储负责严格解码，缺失或无法解码为空；布尔、小数、不完整整数文本和 int 溢出拒绝，难度字符串只映射 easy/normal/hard。服务处理业务范围、10分倍数、缺省与最高分计算，逐字段保留合法值；读盘失败仍使用可读合法字段和默认值继续初始化。首次 load 的分数从默认0变为有效值也发对应 highScoreChanged。

修改先完整提交缓存，再完成必要保存尝试，最后发送实际变化通知；初次加载同样先提交全部字段再通知。通知回调读取任何字段均得到新记录。写失败保留内存与未保存标记，不抑制通知；下一次正常选择难度或终局 recordScore 写出全份缓存，成功清标记；纯重试不发数据变化通知。

QSettingsStore 仅写实现方案 4.2 节的四个键并保留其他键，每次操作创建局部 QSettings，保持原子同步要求、关闭回退，保存后sync/status检查。存储作读写诊断，服务内部处理加载失败及保存标记；没有界面提示、故障通知、后台重试或通用事件体系。

Difficulty 元类型在 SettingsService.h 的应用层、snake 命名空间外用 Q_DECLARE_METATYPE(snake::Difficulty) 声明，信号测试在创建 QSignalSpy 前调用 qRegisterMetaType<snake::Difficulty>() 登记，领域头不引入 Qt。业务枚举与 QML 枚举桥接仍按原有逐值映射；服务信号不使用展示层枚举。

| 订阅者 | SettingsService 信号 | 精确同步规则 |
| --- | --- | --- |
| DifficultyViewModel | selectedDifficultyChanged | 更新选择、中文名称、间隔及所选最高分；不刷新三档固定成绩 |
| DifficultyViewModel | highScoreChanged(difficulty) | 只更新对应档位成绩；与所选档匹配才更新 selectedBestScore |
| GameStatusViewModel | highScoreChanged(difficulty) | 只在与当前会话展示难度匹配时读取并更新 bestScore |
| ResultViewModel | highScoreChanged(difficulty) | 会话 GameOver/Won 且难度匹配才更新 bestScore，其他通知忽略 |

GameStatus/Result 仍订阅 sessionChanged，在会话变化时同步本局信息和对应最高分；设置通知只处理相关成绩。SettingsService 由 DI 直接注入使用它的 VM，父级 VM 不再转交服务，不代替子 VM 订阅；QML 继续只绑定 VM 的属性通知。

### 4.5 装配接口与依赖寿命

| 接口或依赖 | 目标契约 | 所有权与前置条件 |
| --- | --- | --- |
| `makeApplicationProvider` | 接收 `GameSessionService&`、`SettingsService&`，返回 `std::shared_ptr<ApplicationInstanceProvider>` | 入口服务已初始化，寿命覆盖 Bootstrapper；Provider 持有注入器 |
| `ApplicationInstanceProvider` | `InstanceProvider<Injector>`，`Injector` 由应用绑定推导 | 按引用绑定会话和设置，按值绑定同一个 `std::shared_ptr<IWindowManager>` 与 Game 创建回调 |
| `IoC` | `TypedIoC<ApplicationInstanceProvider>` | 装配层专用，具体类型与安装的 Provider 一致；配置完成并绑定后可在 GUI 线程创建对象 |
| `CreateGameViewModel` | `std::function<std::unique_ptr<GameViewModel>()>`，由 Shell 按值持有 | 生产回调执行 `IoC::Create<GameViewModel>()`；每次得到完整、未开始、未激活、无 parent 的新 Game，失败可由 Shell 处理 |
| AppBootstrapper | 构造借用会话和设置，`bool configure()` 安装 Provider 与 Shell 根工厂，`void onStartup()` 显示根 | 窗口服务从已安装的 Provider 解析；根 VM 与 Provider 随框架清理 |

Boost.Ext.DI v1.3.2 的 `include/boost/di.hpp` 和 Boost Software License 1.0 计划存放于 `third_party/boost-di/`。加入依赖时校验头文件 SHA-256 为 `1680ca33ffa04457edcea5c14346ad6e3138d8bb34d4fe074a59e13e34b54827`。`SnakeBoostDI` 仅供装配与相关测试私有使用。

`makeApplicationProvider` 将一份 Boost.Ext.DI 注入器移入 Provider。外部 `ctor_traits` 显式列出八个 VM 的构造依赖，排除 `QObject* parent`。根工厂用 `IoC::Create<ShellViewModel>()`，首次仅构造 Shell/Home/Difficulty。Game 回调在同一绑定期创建 Game/Board/Status/Pause/Result，既有会话和设置服务由各 VM 按需直接接收。根与 Game 的创建使用同一个窗口服务绑定，VM 的独占构造与共享服务的作用域分别由返回类型和应用绑定决定。

注入器绑定示意如下。创建回调使用临时值绑定，让注入器持有回调副本，避免引用局部回调变量。会话、设置服务由入口持有，按左值引用绑定。

```cpp
namespace di = boost::di;
std::shared_ptr<IWindowManager> windows = std::make_shared<WindowManager>();
return di::make_injector(
    di::bind<GameSessionService>.to(session),
    di::bind<SettingsService>.to(settings),
    di::bind<IWindowManager>.to(std::move(windows)),
    di::bind<CreateGameViewModel>.to(CreateGameViewModel{createGameViewModel}));
```

`createGameViewModel` 在推导注入器类型前声明，在 `IoC` 别名定义后实现，函数体调用 `IoC::Create<GameViewModel>()`。装配测试可以直接通过具体 Provider 构造 Shell 和 Game，生产回调的延迟调用则通过真实 Bootstrapper 的绑定期验证。

Conductor 成员使用框架 addItem(unique_ptr&&) 接管。固定 QObject 子对象交接前验证非空、无 parent、同线程，设置父对象并 release 临时 unique_ptr；其父树是唯一删除者。模型地址在 Board 寿命内稳定，固定 VM 地址在所属页面寿命内稳定。服务与存储的寿命由入口或共享指针管理。

### 4.6 Shell、Home 与 Difficulty

| 类型 | 构造依赖与持有 | 公开展示接口 |
| --- | --- | --- |
| ShellViewModel | 框架 `Conductor<ScreenViewModel>::Collection::OneActive`；构造接收 unique_ptr<HomeViewModel>、CreateGameViewModel，另有可选 QObject parent | 继承 activeItem；bool canWindowDeactivated；当前 Game 用 QPointer 访问，无自建弹窗属性 |
| HomeViewModel | 框架 ScreenViewModel；GameSessionService&、shared_ptr<IWindowManager>、unique_ptr<DifficultyViewModel>、可选 parent | difficulty（CONSTANT）；bool canStartGame；startGame()、startRequested() |
| DifficultyViewModel | 框架 ViewModelBase；GameSessionService&、SettingsService&、shared_ptr<IWindowManager>、可选 parent | selectedDifficulty、selectedDifficultyName、selectedIntervalMs、easyBestScore/normalBestScore/hardBestScore/selectedBestScore、canSelectDifficulty；selectDifficulty(int) |

Home.canStartGame 要求 isActive、会话 Ready、窗口服务不忙；startGame 复核后只发意图。Home 激活/停用通过仅 C++ 的 `setInteractionEnabled(bool)` 更新 Difficulty 条件；Difficulty.canSelectDifficulty 同时检查 Ready 和窗口服务不忙，严格校验枚举后调用会话，保存失败仍显示内存选择。相关业务 canXxx 均有 NOTIFY，并订阅 busyChanged。

Shell 构造登记和选择 Home；首次激活由集合基类激活 Home，不提前激活子项。开始流程固定为：复核当前 Home/无 Game/无在途开始 → 设作用域开始标记 → 调用创建回调 → initialize 候选 → addItem 接管但不选中 → beginSession → 成功 activateItem(Game)。创建返回空或抛异常时记录诊断、清标记并保留 Home，创建异常在 Shell 的 C++ 意图处理边界收敛。接管失败时也保留 Home。beginSession 被拒绝时关闭已接管候选，开始标记覆盖整个流程。正常生命周期钩子不抛异常，异常激活的诊断与会话清理安排在当前转换栈退出后。

Game 返回用例成功后发 homeRequested，Shell 核对当前活动对象与请求源，先 activateItem(Home)，再 closeItem(旧 Game)，清空当前 Game 的访问指针。业务不提供额外关闭守卫，集合默认策略关闭成员；实际完成观察成员/选择和 deactivated(true) 通知，不假设 void 方法返回即代表回收完成。先卸载旧 View、再释放 VM 由框架协调，不调用手工 delete/deleteLater。

`Q_INVOKABLE void windowDeactivated()` 只在当前 Game.canPauseForWindowInactive 时转发暂停，不操作 QML 焦点。收到已关闭 Game 的旧意图不操作新实例。主窗口退出交给框架，无额外退出确认。

### 4.7 Game、Board 与 GameStatus

| 类型 | 构造依赖与持有 | 只读属性与操作 |
| --- | --- | --- |
| GameViewModel | 框架集合型 Conductor；GameSessionService&、shared_ptr<IWindowManager>、unique_ptr<BoardViewModel>、unique_ptr<GameStatusViewModel>、unique_ptr<PauseViewModel>、unique_ptr<ResultViewModel>、可选 parent | board/status（CONSTANT）；继承 activeItem 表示覆盖层；canPauseGame/canResumeGame/canTogglePauseGame/canRestartGame/canGoHome/canPauseForWindowInactive |
| BoardViewModel | 框架 ViewModelBase；GameSessionService&、shared_ptr<IWindowManager>、可选 parent；持有 BoardCellModel | model（CONSTANT）、direction、description、canTurn；Q_INVOKABLE void turn(int) |
| GameStatusViewModel | 框架 ViewModelBase；GameSessionService&、SettingsService&、可选 parent | score/bestScore/snakeLength/intervalMs、difficulty、difficultyName |

Game 集合接管 Pause/Result，固定 QObject 子树接管 Board/Status，不另造 overlay Conductor 对象。覆盖 `QObject *determineNextItemToActivate(const QList<QObject*>&, int)` 返回 nullptr，让 Running/Ready 时 activateItem(nullptr) 清空选择；Paused 选择 Pause，GameOver/Won 选择 Result。切换普通停用旧覆盖层并保留两个 VM，不 closeItem 暂停或结算项。生命周期重写调用框架集合基类传播激活/停用，不能只切换指针遗漏生命周期。

Game QML 操作均要求 isActive、无 interactionPending、服务不忙；pause/失焦另需 Running，resume 需 Paused，toggle 需 Running/Paused，restart/goHome 需非 Ready。Board.canTurn 要求父 Game 可交互、服务不忙且 Running；父通过仅 C++ 的 setInteractionEnabled(bool) 同步，canXxx 变化通知后 QML 重算。

| 入口 | 条件与行为 |
| --- | --- |
| `bool beginSession()`（仅 C++） | 已初始化、Ready、无待确认、服务不忙，不要求活动；调用 start，成功不自行激活，不注册为 Q_INVOKABLE |
| `Q_INVOKABLE void pauseGame()/resumeGame()` | 复核条件，调用 pause(User)/resume |
| `Q_INVOKABLE void togglePauseGame()` | 根据会话事实选择暂停或继续 |
| `Q_INVOKABLE void pauseForWindowInactive()` | Running 时 pause(WindowInactive)，已暂停不覆盖原因 |
| `Q_INVOKABLE void restartGame()/goHome()` | Running 先 pause(Confirmation)，Paused 异步确认；终局直接执行；returnHome 成功后才发 homeRequested |

构造/initialize/activate 不自动开始会话。Game 激活时按已提交会话刷新投影及选择，停用禁用 Board、使旧确认失效并传播集合生命周期，不把普通停用当作会话清理。退出由框架清理窗口和根 VM，入口会话析构最终取消调度且不结算放弃局。Game 析构不得修改共享会话，避免旧实例延迟释放时影响后来开始的新局。

Board 订阅 sessionChanged，提交模型投影、已提交 direction 及中文 description；请求 turn 严格检查枚举再调用会话，拒绝不重置时钟。Status 订阅 sessionChanged 与匹配难度的 highScoreChanged，Ready 时分数/长度为 0。展示缓存不复制规则。

### 4.8 Pause、Result 与业务确认续接

| 业务类型 | 依赖与只读属性 | 操作与父协作 |
| --- | --- | --- |
| PauseViewModel : ScreenViewModel | GameSessionService&、可选 parent；pauseReason、pauseText；canResumeGame/canRestartGame/canGoHome | resumeGame/restartGame/goHome 发 resumeRequested/restartRequested/homeRequested，不直接调用会话修改或同级 VM |
| ResultViewModel : ScreenViewModel | GameSessionService&、SettingsService&、可选 parent；won、endReason、resultText、score/bestScore；canRestartGame/canGoHome | restartGame/goHome 发 restartRequested/homeRequested；只在终局且难度匹配时更新最高分 |
| 父可用条件 | Pause 的 setOperationAvailability(bool canResume,bool canRestart,bool canHome)，Result 的双 bool 版本，仅 C++ | 子项还须 isActive；Game 更新可用状态，实际变化才发 NOTIFY；数据仍读取共享会话/设置 |

所有 QML 操作为显式 Q_INVOKABLE void。确认文案使用框架 ConfirmationRequest，不增加游戏操作枚举到确认 VM。Game 内部保存待执行操作、interactionPending、请求代次和 QPointer<ConfirmActionViewModel>；确认对象不注册到 Game 集合，不挂到业务父树。

| 异步路径 | 业务处理 |
| --- | --- |
| 请求 | 先暂停并锁定，再创建框架确认 VM；showDialogAsync 消费 unique_ptr，以 Game 为 requester，DialogOptions 显式给原生标题 |
| 接受 true | then(this, ...) 验证代次、isActive 和 Paused，仅执行对应操作；返回时先清理待执行状态，再发 homeRequested，避免之后访问已关闭页面 |
| 取消 false / 空结果 | 清待执行状态并解锁，保持 Paused，不执行重开或返回 |
| 异常或同步抛出 | onFailed(this, ...) 与 catch 都检查当前请求、清锁、内部诊断，保持暂停 |
| 页面停用 | 增代次使旧续接失效，通过仍有效确认 VM 的 tryClose(std::nullopt) 请求关闭，清理交互状态 |
| 请求者销毁 | 框架关闭其弹窗；带 QObject 上下文的续接不会访问已销毁 Game |

窗口 busy 与 interactionPending 共同决定 canXxx，锁不能在仅关闭 View 后就提前释放。QFuture.cancel 不用于关窗；不调用框架没有公开的按请求者取消 API。单服务只支持一个弹窗，忙/所属窗口不可用/加载失败以 Future 异常处理。Game 的请求代次用于业务有效性，不假设框架提供通用取消协议。

### 4.9 BoardCellModel

| 成员 | 目标契约 | 数据与通知 |
| --- | --- | --- |
| 构造及属性 | explicit BoardCellModel(QObject *parent=nullptr)；rows/columns（int，CONSTANT）均20 | 初始400格Empty，QML不可创建；BoardViewModel用QObject父关系持有 |
| 模型方法 | int rowCount(const QModelIndex &parent={}) const；QVariant data(const QModelIndex&,int role) const；QHash<int,QByteArray> roleNames() const，均override | 无父返回400，有父返回0；非法索引、非零列或未知角色返回无效QVariant |
| 角色 | RowRole=Qt::UserRole+1、ColumnRole、CellTypeRole；row/column/cellType | row=index/20，column=index%20，cellType为Empty/Head/Body/Food对应整数 |
| 投影 | void applySnapshot(const GameSnapshot&) | 从合法快照生成投影；空蛇清空，不改变宽高或行数，不参与规则 |
| 通知 | dataChanged(first,last,{CellTypeRole}) | 提交全部格子后只通知变化类型，合并连续变化索引；普通移动不用reset/插删；无变化不通知 |

使用 QAbstractItemModelTester 检查模型约束，QSignalSpy 检查角色/区间。方向变化不改变格子角色时由 BoardViewModel.directionChanged 驱动眼睛。[QAbstractListModel 官方说明](https://doc.qt.io/qt-6.8/qabstractlistmodel.html)

## 5. 已有框架接口的使用边界

| 框架接口 | 本项目用法与注意事项 |
| --- | --- |
| ViewModelBase / ScreenViewModel | 包含公开头；继承现有属性/生命周期，业务不重复 QML 注册基类；setAndNotify 不自动推导相关属性通知 |
| Collection.OneActive | addItem(unique_ptr&&) 返回 bool；activateItem/deactivateItem/closeItem 返回 void；空项默认可能选邻居，只有 Game 重写策略后保证空覆盖层 |
| BootstrapperBase | configure 中 setInstanceProvider 与 registerRootFactory<ShellViewModel>；框架绑定并取得窗口服务后，onStartup 调用 displayRootViewFor；run 只调用一次 |
| InstanceProvider / TypedIoC | 具体 Provider 持有应用注入器；装配层在绑定期调用 `IoC::Create<T>()`，窗口服务使用 `windowManager()` 取得应用绑定的共享实例 |
| ViewLocator | configure 中添加 `{qrc:/qt/qml/QtSnakeLab/, snake, views}` 搜索根，自动处理八对业务视图；配置成功由 Bootstrapper 冻结，框架默认确认根保留 |
| ViewHost | QML model 为 QObject，item/errorString 只读；typed 初始属性注入，模型身份变化重建 View，不管理 VM 生命周期 |
| IWindowManager | showDialogAsync(unique_ptr<QObject>,QObject*,const DialogOptions&={}) → QFuture<DialogResult>；busy/currentDialog 只借用观察 |
| DialogResult | optional<bool>：true 接受、false 明确取消、nullopt 无决定关闭；异常独立处理 |
| ConfirmActionViewModel | 构造只接收 ConfirmationRequest；accept/cancel 经 tryClose 提交结果；没有旧业务 finished/canAccept/canCancel 契约 |

模板 Conductor 派生类型的 moc 适配按框架 Shell 示例：Q_MOC_RUN 分支声明实际 `ConductorCollectionOneActiveBase`，正常编译分支使用模板集合类型；业务类保留自己的 Q_OBJECT 和不可创建 QML 类型声明。非模板基类的元对象给 QML 解析继承属性，不能另写同名支撑类来绕过。

**旧设计迁移清单**：不再实现 ViewRegistry、ActionBinding、ActionButton、KeyActionBinding、IDialogService、DialogService、DialogHost 以及业务 ConfirmAction VM/View；固定映射、cancelFor、removeItem 和手工根引擎流程撤销。以上名称只用于识别已废弃设计，不能继续出现在目标文件、生产接口或新测试责任中。

## 6. QML 装配、操作与焦点

### 6.1 页面装配示意

以下四张图于 2026-10-29 补充，用页面外观解释可见区域、业务 ViewModel 和框架宿主的对应关系。白底区域是文档注释，深色区域是目标界面；编号、虚线与类型名不是实际界面元素。所有图片均为“方案示意·未实现”，不作为 Qt 运行截图或验收证据；样例数据不读写用户记录。

**首页：根窗口 → 活动页面 → 难度子区域。** 框架创建 `ShellView.qml` 并注入根 VM；页面宿主绑定 `Shell.activeItem`，首页内的难度宿主绑定 `Home.difficulty`。开始按钮只调用 Home 的意图入口，由 Shell 调用注入的回调创建 Game 并在开始成功后导航。

![首页装配：Shell 根窗口、Home 页面与 Difficulty 子区域](images/snake-home-assembly.png)

**游戏页：两个固定子区域，加一个与棋盘重叠的覆盖层宿主。** Board 和 GameStatus 分别绑定 `Game.board`、`Game.status`；第三个宿主绑定 `Game.activeItem`，运行时为 null。统计子 View 只负责展示，暂停、重开与返回按钮属于 Game 页；虚线仅标记覆盖层范围。

![游戏页装配：棋盘、统计和运行时为空的覆盖层宿主](images/snake-game-assembly.png)

**暂停与结算：同一宿主按当前活动项装配。** 暂停对应 Pause，失败和胜利对应 Result 的不同终局事实；它们是互斥状态，不是同时显示的三个页面。暂停、结算和再玩保留同一 Game 与子 VM，View 随活动项切换重建；成功返回首页才关闭并回收 Game。

![覆盖层装配：Pause 暂停，以及 Result 的失败和胜利状态](images/snake-overlays-assembly.png)

**确认：框架单独创建原生模态窗口。** 图中两个窗口并列是为了说明边界，不约定系统实际窗口位置。Game 先暂停并锁定交互，通过 `IWindowManager` 请求框架内置确认 VM/View；确认内容不挂在 Game 覆盖层宿主上。仅 true 授权后续操作，取消、无结果和异常保持暂停；完整代次与寿命条件见第 4.8 节。

![确认装配：暂停主窗口与框架独立模态确认窗口](images/snake-confirmation-assembly.png)

以上图片便于从界面定位类型和宿主。文档使用 PNG 预览，同目录保留同名 SVG 作为可编辑源文件；修改 SVG 后须同步重新导出 PNG。第 8 节 Mermaid 图继续说明文件装配、绑定及依赖/所有权。样例棋盘分数与蛇长满足“每吃一个食物加 10 分、长度增加一格”：120 分对应 15 格，满格 400 格对应 3970 分。

### 6.2 绑定、输入与焦点

Shell 根窗口由框架 WindowManager 创建并注入；业务八个 View 的 `QT_RESOURCE_ALIAS` 均为 `views/XxxView.qml`。C++ VM 使用 QML_ELEMENT/QML_UNCREATABLE，业务枚举桥接保持逐值映射；主题按 QML 单例登记。

```qml
import QtQuick
import QtQuick.Controls
import Caliburn.Micro.Qt 1.0
import QtSnakeLab 1.0

ApplicationWindow {
    id: root
    required property ShellViewModel viewModel
    width: 1280
    height: 800
    // visible 由框架在激活根模型后设置。
    onActiveChanged: {
        if (!active && viewModel && viewModel.canWindowDeactivated)
            viewModel.windowDeactivated()
    }
    ViewHost {
        anchors.fill: parent
        focus: true
        model: root.viewModel ? root.viewModel.activeItem : null
    }
}
```

GameView 的布局分别使用 ViewHost 绑定 viewModel.board、viewModel.status、viewModel.activeItem，覆盖层宿主叠放在棋盘区域；父 viewModel 为空时 model 设 null。Home 同理装配 difficulty。业务 View 根为 FocusScope/Item；这些是装配示意，正式布局待实现。

```qml
Button {
    text: "暂停"
    enabled: root.viewModel !== null && root.viewModel.canPauseGame
    onClicked: { if (root.viewModel) root.viewModel.pauseGame() }
}
```

上例假定所在 View 已声明 typed Game VM。没有额外反射动作层；objectName 只用于测试和对象标识。键盘使用原生 Keys.AfterItem，先让焦点控件处理，过滤自动重复/修饰键/已消费事件，匹配且 canXxx 才执行并接受。方向键/WASD 在 Board 输入区域调用 turn(int)，空格/Esc 沿焦点路径到 Game，按钮已消费空格不再切换暂停。

焦点属于业务 View：各 View 可提供只读 defaultFocusItem，业务在 host.itemChanged/组件完成及相关状态通知后选择目标；不要求框架 ViewHost 具有该接口。开始/继续/重开到棋盘，暂停/取消确认到继续按钮，终局到再玩，首页到开始。确认窗口关闭时框架先恢复有效原焦点，业务再按当前状态纠正目标；失焦不强制聚焦、不自动继续。只在窗口活动且目标可见启用时请求焦点，不把控件指针传给 VM。

## 7. 测试目标与验收

### 7.1 替身与夹具

| 计划文件 | 职责 |
| --- | --- |
| `tests/support/ManualTickSource.h` | 手动触发当前单次安排，替换/取消后旧安排不可触发 |
| `tests/support/MemorySettingsStore.h` | 内存记录及可控 load/save 失败；供真实设置服务与会话使用 |
| `tests/support/FakeWindowManager.h` | 实现当前完整 IWindowManager 接口，保持 shared_ptr 无 parent；可控 QPromise/Future 的接受/取消/nullopt/失败与 busy 通知，不伪装成旧同步 bool 回调 |
| `tests/support/SnakeGameTestAccess.h` | 仅测试构造合法边界快照与受控随机序列 |
| `tests/qml/quicktest_main.cpp` | 复用业务模块，显式保留静态插件，登记实际 VM 与测试依赖，QML 使用 tst_*.qml |

FakeWindowManager 不负责证明真实窗口/焦点；这部分通过真实框架接入测试和人工 GUI 验收。ViewLocator 配置进程级不可解冻，需要不同映射的场景使用独立 CTest 进程，不使用框架私有重置接口。

### 7.2 业务测试与场景

| 测试文件 | 验证责任 |
| --- | --- |
| `tests/cpp/TestSnakeGame.cpp` | 已覆盖初始化与快照隔离、移动与转向、增长计分、墙/身体、尾格、食物、满格、终局与重置，以及随机回调失败后的状态一致性 |
| `tests/cpp/TestGameSession.cpp` | 已覆盖五状态、转向窗口、暂停恢复、重开返回、结算一次和真实 QTimer 的取消、替换及单次触发 |
| `tests/cpp/TestSettingsService.cpp` | 已覆盖默认及非法数据、分档最高分、精确通知、完整缓存、保存失败与重试 |
| `tests/cpp/TestQSettingsStore.cpp` | 已覆盖严格解码、四键读写、其他键保留、隔离路径、跨实例恢复与读写失败 |
| `tests/cpp/TestViewModelComposition.cpp` | 直接验证生产 Provider 绑定、Shell 与 Game 各自的构造注入、同一窗口/会话/设置服务、根对象无 parent、子对象接管与每次独占创建的新身份 |
| `tests/cpp/TestNavigation.cpp` | 创建回调返回空或抛异常时留 Home 且可重试、重复开始、Game 空/Pause/Result 选择、Home VM 保留、返回后 Game 回收与再次创建；核对真实 void 请求和通知 |
| `tests/cpp/TestGameConfirmation.cpp` | 先暂停、锁覆盖结果交付、接受/取消/nullopt/异常、重复请求、停用/销毁与旧代次结果隔离 |
| `tests/cpp/TestPresentation.cpp` | 属性/条件通知、方向校验、Pause/Result 意图、按终局难度更新成绩、BoardCellModel 数据与通知 |
| `tests/cpp/TestFrameworkIntegration.cpp` | 阶段 3 已覆盖生产 Bootstrapper 与 Provider、静态资源、typed Shell/Home 注入和激活、共享窗口服务、View 先于 VM 释放及退出/失败后解绑 IoC。Game 按需创建随业务装配补充。 |
| `tests/qml/tst_game_flow.qml` | 实际首页/游戏/覆盖层、按钮与 enabled、键盘传播/重复过滤、暂停/结算/确认后焦点及旧页面无悬挂绑定 |

只测试业务对框架的使用，不新增项目内通用生命周期、动作绑定、视图注册器或弹窗服务的单元测试。模型使用 QAbstractItemModelTester 和 QSignalSpy；会话/VM 使用真实 SettingsService 与隔离存储。Qt Quick 集成测试通过会话/手动时钟推进终局，不直写 VM 伪造业务结果。

CTest 默认离屏/software，Qt Quick Test 另需 QuickTest；all_qmllint 检查业务模块。自动结果不能替代 Cocoa/麒麟原生模态窗口、失焦、尺寸、高 DPI 和分发检查。测试不接触用户真实设置，不使用长等待验证规则正确。

## 8. 三类关系图

图中标注“框架”的节点是外部依赖，业务节点描述首版目标结构。启动时仅装配该阶段所需的 VM。

### 8.1 QML 文件装配图

```mermaid
flowchart TB
    Bootstrap["框架 Bootstrapper / WindowManager"] --> Shell["ShellView.qml：根窗口"]
    Shell --> PageHost["框架 ViewHost：Shell.activeItem"]
    PageHost --> Home["HomeView.qml"]
    PageHost --> Game["GameView.qml"]
    Home --> DifficultyHost["框架 ViewHost：difficulty"] --> Difficulty["DifficultyView.qml"]
    Game --> BoardHost["框架 ViewHost：board"] --> Board["BoardView.qml"]
    Game --> StatusHost["框架 ViewHost：status"] --> Status["GameStatusView.qml"]
    Game --> OverlayHost["框架 ViewHost：Game.activeItem"]
    OverlayHost --> Pause["PauseView.qml"]
    OverlayHost --> Result["ResultView.qml"]
    Windows["框架 IWindowManager 确认请求"] --> Dialog["框架独立 ApplicationModal 窗口"]
    Dialog --> Confirm["框架内置 ConfirmActionView"]
    Home -.-> Theme["业务 Theme.qml / 原生 Button / Keys"]
    Game -.-> Theme
```

Home/Game 为可加载页面，覆盖层模型可为空。确认窗口独立于 Shell 内容树，业务不声明宿主。框架 ViewHost 只装配 Item；Shell 根窗口由窗口服务直接加载。

### 8.2 QML 与 ViewModel 绑定图

```mermaid
flowchart LR
    ShellVM["ShellViewModel"] -->|activeItem / canWindowDeactivated| Shell["ShellView.qml"]
    Shell -->|windowDeactivated| ShellVM
    HomeVM["HomeViewModel"] -->|difficulty / canStartGame| Home["HomeView.qml"]
    Home -->|startGame| HomeVM
    DifficultyVM["DifficultyViewModel"] -->|难度 / 成绩 / canSelectDifficulty| Difficulty["DifficultyView.qml"]
    Difficulty -->|selectDifficulty| DifficultyVM
    GameVM["GameViewModel"] -->|board / status / activeItem / canXxx| Game["GameView.qml"]
    Game -->|暂停 / 继续 / 重开 / 返回| GameVM
    BoardVM["BoardViewModel"] -->|模型 / 方向 / canTurn| Board["BoardView.qml"]
    Board -->|turn| BoardVM
    StatusVM["GameStatusViewModel"] -->|统计 / 成绩| Status["GameStatusView.qml"]
    PauseVM["PauseViewModel"] -->|暂停事实 / canXxx| Pause["PauseView.qml"]
    Pause -->|继续 / 重开 / 返回意图| PauseVM
    ResultVM["ResultViewModel"] -->|终局事实 / canXxx| Result["ResultView.qml"]
    Result -->|再玩 / 返回意图| ResultVM
    FrameworkVM["框架 ConfirmActionViewModel"] <-->|文案 / accept / cancel| Confirm["框架内置确认 View"]
```

View→VM 直接调用明确方法，enabled 直接绑定业务条件，无自动动作绑定。所有业务 View 创建前 typed 注入；子 VM 组合、意图转接和窗口 Future 续接均在 C++ 中完成。

### 8.3 C++ 依赖与所有权图

```mermaid
classDiagram
    class FrameworkCollection["框架 Collection.OneActive"]
    class FrameworkScreen["框架 ScreenViewModel"]
    class FrameworkBase["框架 ViewModelBase"]
    FrameworkBase <|-- FrameworkScreen
    FrameworkScreen <|-- FrameworkCollection
    FrameworkCollection <|-- ShellViewModel
    FrameworkCollection <|-- GameViewModel
    FrameworkScreen <|-- HomeViewModel
    FrameworkScreen <|-- PauseViewModel
    FrameworkScreen <|-- ResultViewModel
    FrameworkBase <|-- DifficultyViewModel
    FrameworkBase <|-- BoardViewModel
    FrameworkBase <|-- GameStatusViewModel
    class FrameworkBootstrapper["框架 BootstrapperBase"]
    FrameworkBootstrapper <|-- AppBootstrapper
    FrameworkBootstrapper *-- ShellViewModel : 根独占
    FrameworkBootstrapper o-- ApplicationInstanceProvider : 绑定期持有
    FrameworkBootstrapper o-- IWindowManager : 从 Provider 取得
    ApplicationInstanceProvider *-- BoostInjector : 持有
    BoostInjector o-- IWindowManager : 同一实例绑定
    BoostInjector ..> ShellViewModel : 独占创建
    ShellViewModel *-- HomeViewModel : 集合接管
    ShellViewModel *-- GameViewModel : 按需集合接管
    ShellViewModel *-- CreateGameViewModel : 按值持有回调
    HomeViewModel *-- DifficultyViewModel : QObject父树
    GameViewModel *-- BoardViewModel : QObject父树
    GameViewModel *-- GameStatusViewModel : QObject父树
    GameViewModel *-- PauseViewModel : 集合接管
    GameViewModel *-- ResultViewModel : 集合接管
    BoardViewModel *-- BoardCellModel
    CreateGameViewModel ..> ApplicationInstanceProvider : 经 IoC 请求创建
    BoostInjector ..> GameViewModel : 按需独占创建
    GameViewModel ..> IWindowManager : 异步确认
    HomeViewModel ..> IWindowManager : busy观察
    DifficultyViewModel ..> IWindowManager : busy观察
    BoardViewModel ..> IWindowManager : busy观察
    IWindowManager *-- ConfirmActionViewModel : 框架临时接管
    class EntryRuntime["入口运行依赖"]
    EntryRuntime *-- QSettingsStore
    EntryRuntime *-- SettingsService
    EntryRuntime *-- QtTickSource
    EntryRuntime *-- GameSessionService
    AppBootstrapper ..> EntryRuntime : 借用
    BoostInjector ..> EntryRuntime : 借用会话与设置服务
    GameSessionService *-- SnakeGame
    GameSessionService ..> ITickSource
    ITickSource <|-- QtTickSource
    GameSessionService ..> SettingsService
    SettingsService ..> ISettingsStore
    ISettingsStore <|.. QSettingsStore
    GameViewModel ..> GameSessionService
    BoardViewModel ..> GameSessionService
    DifficultyViewModel ..> SettingsService
    GameStatusViewModel ..> SettingsService
    ResultViewModel ..> SettingsService
```

组合边表示最终管理责任，不表示关闭后 VM 必须保持 QObject parent 为原管理者；框架可能为等待 View 释放暂时调整父树。框架先销毁已登记 View，再回收成员 VM；业务不依赖内部回收类型。普通根窗口借用 Shell，根由 Bootstrapper 最终删除；模态确认 VM 则由窗口服务消费 unique_ptr 并持有。入口运行依赖长于所有业务借用者，普通 C++ 核心、存储和创建回调由各自持有者释放。
