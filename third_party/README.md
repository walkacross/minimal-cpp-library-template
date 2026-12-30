# third_party

随仓库提供的依赖源码，`cmake/mod_load_or_download_library.cmake` 会优先使用这里的内容。

| 目录 | 版本 | 来源 |
|---|---|---|
| `nlohmann_json` | 3.10.5 | 官方发布包 [json.tar.xz](https://github.com/nlohmann/json/releases/download/v3.10.5/json.tar.xz)，去掉了用不到的 `include/`（多头文件版本），其余未修改 |

googletest 不在这里：只有测试需要它，由 CMake 在 `LIBMINIMAL_BUILD_TESTS=ON` 时下载到构建目录。

**不使用 git submodule。** 即使在 `.gitmodules` 中设置 `shallow = true`，`git clone --recursive` 也会取回上游的全部分支和标签，
nlohmann_json 因此要下载约 170 MB。

升级 nlohmann_json：下载新版本的 `json.tar.xz`，用其中除 `include/` 以外的内容替换整个目录，
再更新 `CMakeLists.txt` 中的版本号、`cmake/mod_nlohmann_json.cmake` 中的 SHA-256 和上面的表格。
