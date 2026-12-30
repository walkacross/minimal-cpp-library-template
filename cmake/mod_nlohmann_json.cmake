include_guard(GLOBAL)

# 源码随仓库放在 third_party/nlohmann_json，升级步骤见 third_party/README.md
macro(load_nlohmann_json root_dir release_version)
    # 打开 install 规则
    set(JSON_Install        ON  CACHE BOOL "" FORCE)
    # 关闭不需要编译的子目标，避免拖慢构建
    set(JSON_BuildTests     OFF CACHE BOOL "" FORCE)
    set(JSON_MultipleHeaders OFF CACHE BOOL "" FORCE)

    load_or_download_library(
        nlohmann_json
        nlohmann_json::nlohmann_json
        ${root_dir}
        https://github.com/nlohmann/json/releases/download/v${release_version}/json.tar.xz
        344be97b757a36c5b180f1c8162f6c5f6ebd760b117f6e64b77866e97b217280
    )
endmacro()
