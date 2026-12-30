cmake_minimum_required(VERSION 3.15 FATAL_ERROR)

# 版本号的唯一来源：pyproject.toml 从这一行读取；package.json 由测试检查是否一致
project(libminimal VERSION 0.1.0 LANGUAGES C CXX)

# ================================================================
# prerequist
# ================================================================

# cxx compile standard
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 静态库也可能被链接进 Python / Node 扩展（共享库），所以统一生成位置无关代码
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 源码里有 UTF-8 中文注释，MSVC 默认按本地代码页解析
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 被其他项目 add_subdirectory 时，默认不构建示例
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(LIBMINIMAL_IS_TOP_LEVEL ON)
else()
    set(LIBMINIMAL_IS_TOP_LEVEL OFF)
endif()

# 库没有标注 __declspec(dllexport)，所以 Windows 上默认构建静态库
if(WIN32)
    set(LIBMINIMAL_SHARED_DEFAULT OFF)
else()
    set(LIBMINIMAL_SHARED_DEFAULT ON)
endif()

option(LIBMINIMAL_BUILD_SHARED   "Build libminimal as a shared library" ${LIBMINIMAL_SHARED_DEFAULT})
option(LIBMINIMAL_BUILD_EXAMPLES "Build the C++ examples"               ${LIBMINIMAL_IS_TOP_LEVEL})
option(LIBMINIMAL_BUILD_TESTS    "Build the C++ unit tests"             OFF)
# 下面两个通常由 pip / npm 打开，不需要手动设置
option(LIBMINIMAL_BUILD_PYTHON   "Build the Python extension module"    OFF)
option(LIBMINIMAL_BUILD_NODE     "Build the Node.js addon"              OFF)

message(STATUS "======================================================")
message(STATUS "libminimal version:  ${PROJECT_VERSION}")
message(STATUS "shared library:      ${LIBMINIMAL_BUILD_SHARED}")
message(STATUS "examples:            ${LIBMINIMAL_BUILD_EXAMPLES}")
message(STATUS "unittest:            ${LIBMINIMAL_BUILD_TESTS}")
message(STATUS "python bindings:     ${LIBMINIMAL_BUILD_PYTHON}")
message(STATUS "node bindings:       ${LIBMINIMAL_BUILD_NODE}")
message(STATUS "======================================================")

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# load custom cmake module
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/api.cmake)

# load third-party
load_nlohmann_json(${CMAKE_CURRENT_SOURCE_DIR} 3.10.5)

# generate library
add_subdirectory(libminimal)

if(LIBMINIMAL_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()

if(LIBMINIMAL_BUILD_PYTHON)
    add_subdirectory(bindings/python)
endif()

if(LIBMINIMAL_BUILD_NODE)
    add_subdirectory(bindings/node)
endif()

if(LIBMINIMAL_BUILD_TESTS)
    load_googletest(${CMAKE_CURRENT_SOURCE_DIR} 1.11.0)
    enable_testing()
    add_subdirectory(test)
endif()

# ================================================================
# install
# ================================================================

# 处理 .in 模板 → 生成 libminimalConfig.cmake 到 build 目录
# INSTALL_DESTINATION 告诉 configure 函数 Config 文件将来安装在哪里
# 函数据此计算出从 Config 文件位置到 prefix 根的相对路径，写入 @PACKAGE_INIT@
configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/libminimalConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/libminimalConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libminimal
)

# 生成版本文件
# SameMinorVersion：0.x 阶段次版本号可能带来不兼容改动，所以 0.1.x 只和 0.1.x 兼容
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/libminimalConfigVersion.cmake
    VERSION       ${PROJECT_VERSION}
    COMPATIBILITY SameMinorVersion
)

# 把 Config 和 ConfigVersion 安装到 prefix
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/libminimalConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/libminimalConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libminimal
)

# ================================================================
# package
# ================================================================
# 效果：cmake --build build --target package
#       生成 libminimal-0.1.0-Linux-x86_64.tar.gz

# 包的基本信息
set(CPACK_PACKAGE_NAME      "libminimal")
set(CPACK_PACKAGE_VERSION         ${PROJECT_VERSION})
set(CPACK_PACKAGE_VENDOR          "libminimal")
set(CPACK_PACKAGE_DESCRIPTION     "Minimal C++ library")

# 只打包 install 规则产生的内容，不打包源码
set(CPACK_GENERATOR               "TGZ")          # .tar.gz
set(CPACK_INSTALL_CMAKE_PROJECTS  "${CMAKE_BINARY_DIR};${PROJECT_NAME};ALL;/")

# CMAKE_SYSTEM_PROCESSOR 可能为空，用 uname 兜底
if(NOT CMAKE_SYSTEM_PROCESSOR)
    execute_process(
        COMMAND uname -m
        OUTPUT_VARIABLE SYS_ARCH
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
else()
    set(SYS_ARCH ${CMAKE_SYSTEM_PROCESSOR})
endif()

# 显式构造文件名，不依赖 CPack 默认拼接
set(CPACK_PACKAGE_FILE_NAME
    "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-${CMAKE_SYSTEM_NAME}-${SYS_ARCH}")

# 不把源码目录打进去
set(CPACK_SOURCE_IGNORE_FILES
    "${CMAKE_BINARY_DIR}"
    "\\.git"
    "third_party"
    "test"
)

# 必须放在所有 CPACK_* 变量之后，否则上面的设置不会生效
include(CPack)
