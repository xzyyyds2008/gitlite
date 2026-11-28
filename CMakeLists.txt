cmake_minimum_required(VERSION 3.10)
project(gitlite LANGUAGES CXX)

# 编译配置：C++17，开启常用警告。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(gitlite
    main.cpp
    src/Utils.cpp
    src/FileList.cpp
    src/Repository.cpp
    src/Objects.cpp
    src/Refs.cpp
    src/Index.cpp
    src/IgnoreRules.cpp
    src/RepoBasic.cpp
    src/RepoCheckout.cpp
    src/RepoMerge.cpp
    src/RepoRemote.cpp
    src/RepoDiff.cpp
    src/SomeObj.cpp
)

target_include_directories(gitlite PRIVATE include)

# 产物固定放在 build/ 下（CMake 默认即在 build 目录中）。

# ==================== ACMOJ 配置（请勿删除）====================
# ACMOJ 的 Git 评测会从仓库根目录读取名为 code 的编译产物。
# 上方必须已经通过 add_executable(gitlite ...) 创建 gitlite 目标。
add_custom_command(
    TARGET gitlite POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:gitlite>"
            "${CMAKE_SOURCE_DIR}/code"
    COMMENT "Copying gitlite executable to ACMOJ artifact: code"
    VERBATIM
)
# ================== ACMOJ 配置结束（请勿删除）==================
