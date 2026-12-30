# 第三方依赖的统一入口：
#   1. third_party/<name> 里有源码 → 直接使用，不需要网络
#   2. 没有 → 下载发布包到构建目录
#
# 下载用压缩包而不是 GIT_REPOSITORY：FetchContent 的浅克隆会取回所有分支的最新提交，
# nlohmann_json 因此要下载约 170 MB，而发布包只有 100 KB。SHA-256 保证内容不会变化。
function(download_library library_name archive_url archive_sha256)
    include(FetchContent)
    message(STATUS "Downloading ${library_name} from ${archive_url}")
    if(POLICY CMP0135)
        # 以解压时间作为文件时间，更换版本后能正确触发重新编译
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(
        ${library_name}
        URL      ${archive_url}
        URL_HASH SHA256=${archive_sha256}
    )
    # 下载并 add_subdirectory。不加 EXCLUDE_FROM_ALL：
    # 它会同时屏蔽 install() 规则，导致依赖的 Config 文件无法安装
    FetchContent_MakeAvailable(${library_name})
endfunction()

macro(load_or_download_library library_name target_name root_dir archive_url archive_sha256)
    set(LIBRARY_DIR "${root_dir}/third_party/${library_name}")

    # 依赖自己声明的 cmake_minimum_required 低于 3.5，CMake 4 会直接拒绝
    if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    endif()

    if(TARGET ${target_name})
        message(STATUS "${target_name} already exists. Skipping ${library_name}.")
    elseif(EXISTS "${LIBRARY_DIR}/CMakeLists.txt")
        message(STATUS "Found existing ${library_name} at ${LIBRARY_DIR}. Using local copy.")
        add_subdirectory(${LIBRARY_DIR})
    else()
        download_library(${library_name} ${archive_url} ${archive_sha256})
    endif()

    unset(LIBRARY_DIR)
endmacro()
