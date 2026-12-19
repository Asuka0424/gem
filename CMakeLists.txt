cmake_minimum_required(VERSION 3.16)
project(GemCrush LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# ---------------------------------------------------------------------------
# 核心库：棋盘 + 算法，不依赖 Qt。
# 成员 A(算法)、B(棋盘) 只改这里的代码，可以脱离 Qt 单独编译、单独测。
# ---------------------------------------------------------------------------
add_library(gemcore STATIC
    src/core/Board.cpp
    src/algo/MatchEngine.cpp
    src/algo/ScoreManager.cpp
    src/algo/ResolutionEngine.cpp
)
target_include_directories(gemcore PUBLIC src)

# ---------------------------------------------------------------------------
# 核心测试：任何时候都能编，不需要 Qt
# ---------------------------------------------------------------------------
add_executable(core_tests tests/test_core.cpp)
target_link_libraries(core_tests PRIVATE gemcore)

enable_testing()
add_test(NAME core_tests COMMAND core_tests)

# ---------------------------------------------------------------------------
# 图形界面：找到 Qt 才编译。没装 Qt 时只出测试程序，不影响 A/B 干活。
# ---------------------------------------------------------------------------
find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets QUIET)

if(QT_FOUND)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    add_executable(gem-crush WIN32
        src/main.cpp
        src/game/GameController.cpp
        src/ui/MainWindow.cpp
        src/ui/BoardView.cpp
    )
    target_link_libraries(gem-crush PRIVATE gemcore Qt${QT_VERSION_MAJOR}::Widgets)

    add_executable(controller_tests
        tests/test_controller.cpp
        src/game/GameController.cpp
    )
    target_link_libraries(controller_tests PRIVATE gemcore Qt${QT_VERSION_MAJOR}::Widgets)
    add_test(NAME controller_tests COMMAND controller_tests)

    message(STATUS "Qt ${QT_VERSION_MAJOR} 已找到，将编译图形界面 gem-crush")
else()
    message(WARNING "未找到 Qt：只编译核心测试 core_tests。装好 Qt 后重新 configure 即可出界面。")
endif()
