# 没装 Qt、没装 CMake 时，用这张脚本编译并运行核心测试
# 用法：在 gem-crush 目录下执行  powershell -ExecutionPolicy Bypass -File build_core.ps1
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

New-Item -ItemType Directory -Force build | Out-Null

g++ -std=c++17 -O2 -Wall -Wextra -Isrc `
    src/core/Board.cpp `
    src/algo/MatchEngine.cpp `
    src/algo/ScoreManager.cpp `
    src/algo/ResolutionEngine.cpp `
    tests/test_core.cpp `
    -o build/core_tests.exe

if ($LASTEXITCODE -ne 0) { throw 'compile failed' }

./build/core_tests.exe
