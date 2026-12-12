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
    GIT_TAG v1.2.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(CaliburnMicroQt)

add_library(SnakeDomain STATIC src/domain/GameTypes.h src/domain/SnakeGame.h src/domain/SnakeGame.cpp)
target_include_directories(SnakeDomain PUBLIC src/domain)
set_target_properties(SnakeDomain PROPERTIES AUTOMOC OFF AUTOUIC OFF)

add_library(SnakeApplication STATIC
    src/application/GameSessionTypes.h src/application/SettingsTypes.h
    src/application/ITickSource.h src/application/ISettingsStore.h
    src/application/GameSessionService.h src/application/GameSessionService.cpp
    src/application/SettingsService.h src/application/SettingsService.cpp
)
target_include_directories(SnakeApplication PUBLIC src/application)
target_link_libraries(SnakeApplication PUBLIC SnakeDomain Qt6::Core)

add_library(SnakeInfrastructure STATIC
    src/infrastructure/QtTickSource.h src/infrastructure/QtTickSource.cpp
    src/infrastructure/QSettingsStore.h src/infrastructure/QSettingsStore.cpp
)
target_include_directories(SnakeInfrastructure PUBLIC src/infrastructure)
target_link_libraries(SnakeInfrastructure PUBLIC SnakeApplication)

add_library(SnakeBoostDI INTERFACE)
target_include_directories(SnakeBoostDI SYSTEM INTERFACE third_party/boost-di/include)

set_source_files_properties(qml/views/ShellView.qml PROPERTIES QT_RESOURCE_ALIAS views/ShellView.qml)
set_source_files_properties(qml/views/HomeView.qml PROPERTIES QT_RESOURCE_ALIAS views/HomeView.qml)
set_source_files_properties(qml/views/DifficultyView.qml PROPERTIES QT_RESOURCE_ALIAS views/DifficultyView.qml)
set_source_files_properties(qml/views/GameView.qml PROPERTIES QT_RESOURCE_ALIAS views/GameView.qml)
set_source_files_properties(qml/views/BoardView.qml PROPERTIES QT_RESOURCE_ALIAS views/BoardView.qml)
set_source_files_properties(qml/views/GameStatusView.qml PROPERTIES QT_RESOURCE_ALIAS views/GameStatusView.qml)
set_source_files_properties(qml/views/PauseView.qml PROPERTIES QT_RESOURCE_ALIAS views/PauseView.qml)
set_source_files_properties(qml/views/ResultView.qml PROPERTIES QT_RESOURCE_ALIAS views/ResultView.qml)
set_source_files_properties(qml/theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE QT_RESOURCE_ALIAS Theme.qml)
qt_add_qml_module(QtSnakeLabModule
    STATIC
    URI QtSnakeLab
    VERSION 1.0
    CLASS_NAME QtSnakeLabModulePlugin
    RESOURCE_PREFIX /qt/qml
    DEPENDENCIES TARGET CaliburnMicroQt
    SOURCES
        src/viewmodels/HomeViewModel.h src/viewmodels/HomeViewModel.cpp
        src/viewmodels/ShellViewModel.h src/viewmodels/ShellViewModel.cpp
        src/viewmodels/DifficultyViewModel.h src/viewmodels/DifficultyViewModel.cpp
        src/viewmodels/GameViewModel.h src/viewmodels/GameViewModel.cpp
        src/viewmodels/GameEnumsQml.h
        src/viewmodels/BoardCellModel.h src/viewmodels/BoardCellModel.cpp
        src/viewmodels/BoardViewModel.h src/viewmodels/BoardViewModel.cpp
        src/viewmodels/GameStatusViewModel.h src/viewmodels/GameStatusViewModel.cpp
        src/viewmodels/PauseViewModel.h src/viewmodels/PauseViewModel.cpp
        src/viewmodels/ResultViewModel.h src/viewmodels/ResultViewModel.cpp
    QML_FILES
        qml/theme/Theme.qml
        qml/views/ShellView.qml qml/views/HomeView.qml qml/views/DifficultyView.qml
        qml/views/GameView.qml qml/views/BoardView.qml qml/views/GameStatusView.qml
        qml/views/PauseView.qml qml/views/ResultView.qml
)
target_include_directories(QtSnakeLabModule PUBLIC src/viewmodels PRIVATE src/app)
target_link_libraries(QtSnakeLabModule PUBLIC Caliburn::MicroQt SnakeApplication PRIVATE SnakeBoostDI Qt6::Quick Qt6::QuickControls2)

add_library(SnakeComposition STATIC src/app/AppBootstrapper.cpp src/app/AppBootstrapper.h
    src/app/ApplicationInstanceProvider.h)
target_include_directories(SnakeComposition PUBLIC src/app)
target_link_libraries(SnakeComposition PUBLIC QtSnakeLabModule PRIVATE SnakeBoostDI Qt6::QuickControls2)

add_executable(QtSnakeLabApp MACOSX_BUNDLE src/app/main.cpp)
target_link_libraries(QtSnakeLabApp PRIVATE SnakeComposition SnakeInfrastructure QtSnakeLabModuleplugin)
set_target_properties(QtSnakeLabApp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.soapgu.qtsnakelab"
    MACOSX_BUNDLE_BUNDLE_NAME "Qt Snake Lab"
)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.8.3 REQUIRED COMPONENTS Test)
    add_executable(TestSnakeGame tests/cpp/TestSnakeGame.cpp)
    target_link_libraries(TestSnakeGame PRIVATE SnakeDomain Qt6::Test)
    add_test(NAME snake_game COMMAND TestSnakeGame)
    set_tests_properties(snake_game PROPERTIES TIMEOUT 30)

    add_executable(TestGameSession tests/cpp/TestGameSession.cpp)
    target_link_libraries(TestGameSession PRIVATE SnakeInfrastructure Qt6::Test)
    add_test(NAME game_session COMMAND TestGameSession)

    add_executable(TestSettingsService tests/cpp/TestSettingsService.cpp)
    target_link_libraries(TestSettingsService PRIVATE SnakeApplication Qt6::Test)
    add_test(NAME settings_service COMMAND TestSettingsService)

    add_executable(TestQSettingsStore tests/cpp/TestQSettingsStore.cpp)
    target_link_libraries(TestQSettingsStore PRIVATE SnakeInfrastructure Qt6::Test)
    add_test(NAME qsettings_store COMMAND TestQSettingsStore)
    set_tests_properties(game_session settings_service qsettings_store PROPERTIES TIMEOUT 30)

    add_executable(QtSnakeLabIntegrationTests tests/cpp/TestFrameworkIntegration.cpp)
    target_link_libraries(QtSnakeLabIntegrationTests PRIVATE
        SnakeComposition SnakeInfrastructure SnakeBoostDI QtSnakeLabModuleplugin Qt6::Quick Qt6::Test)
    add_test(NAME framework_startup COMMAND QtSnakeLabIntegrationTests)
    add_test(NAME framework_startup_failure COMMAND QtSnakeLabIntegrationTests --missing-root-view)
    set_tests_properties(framework_startup framework_startup_failure PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
        TIMEOUT 30
    )
endif()
