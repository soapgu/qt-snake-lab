# 变更记录

## 未发布

- 将 Caliburn.Micro.Qt 从 v1.2.0 升级到 v1.4.0，改用无参 Shell 根工厂，由框架主窗口独占根模型。
- 修正 ShellViewModel 的 moc 基类声明，让 QML 工具能识别继承的属性。
- 建立 Qt 6.8.3、Ninja 和 CMake 调试工程。
- 接入 Boost.Ext.DI、应用 Provider 和静态 QML 模块，支持启动和关闭原生首页。
- 加入启动、关闭和启动失败的集成测试，以及 macOS 和 Linux CI 工作流。
