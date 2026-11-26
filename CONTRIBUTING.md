# 参与开发

在仓库根目录使用 Qt 6.8.3、CMake 3.21 或更新版本、Ninja 和支持 C++17 的编译器。安装 Qt Quick 和 Qt Quick Controls 随 Qt 提供的对应组件。

```sh
cmake --preset debug -DCMAKE_PREFIX_PATH="$QT_ROOT"
cmake --build --preset debug
cmake --build --preset debug --target all_qmllint
ctest --preset debug
```

`QT_ROOT` 指向当前平台的 Qt kit。首次配置需要访问 GitHub。离线或联调时，在配置命令中增加 `-DFETCHCONTENT_SOURCE_DIR_CALIBURNMICROQT="$CALIBURN_SOURCE"`，其中 `CALIBURN_SOURCE` 指向已有的完整框架源码。切换源码来源时，使用独立构建目录。验证记录注明覆盖源码的实际提交。

在 Qt Creator 中打开根 CMakeLists.txt 并选择 Qt 6.8.3 kit。个人 CMake 设置可以保存在 `CMakeUserPresets.json`。提交变更时，说明验证命令、结果和仍需验证的平台。
