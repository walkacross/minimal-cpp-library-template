include_guard(GLOBAL)

# 升级版本时，同时更新 SHA-256 和 CMakeLists.txt 中的版本号
macro(load_googletest root_dir release_version)
    # googletest 只用于本项目的测试，不随 libminimal 安装
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    # MSVC：与其余目标使用相同的运行时库
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    load_or_download_library(
        googletest
        gtest
        ${root_dir}
        https://github.com/google/googletest/archive/refs/tags/release-${release_version}.tar.gz
        b4870bf121ff7795ba20d20bcdd8627b8e088f2d1dab299a031c1034eddc93d5
    )

    # googletest 1.11 对自身开启 -Werror，较新的编译器会因为新增的警告而构建失败
    if(NOT MSVC)
        target_compile_options(gtest PRIVATE -Wno-error)
        target_compile_options(gtest_main PRIVATE -Wno-error)
    endif()
endmacro()
