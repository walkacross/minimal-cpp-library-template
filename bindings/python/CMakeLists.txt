find_package(Python 3.10 REQUIRED COMPONENTS Interpreter Development.Module)
find_package(pybind11 3.0 CONFIG REQUIRED)

# 每个 C++ 命名空间对应 src/ 下的一个文件
pybind11_add_module(libminimal_python MODULE
    src/module.cpp
    src/basics.cpp
    src/finance.cpp
    src/intermediate_config.cpp
    src/intermediate_data.cpp
    src/intermediate_data_container.cpp
    src/utility.cpp
)

# 核心保持 C++14，绑定层单独使用 C++17
set_target_properties(libminimal_python PROPERTIES
    OUTPUT_NAME  _libminimal
    CXX_STANDARD 17
)
target_link_libraries(libminimal_python PRIVATE libminimal::libminimal)
target_compile_definitions(libminimal_python PRIVATE LIBMINIMAL_VERSION="${PROJECT_VERSION}")

# 装进 wheel 里的 libminimal/ 包目录；COMPONENT 与 pyproject.toml 的 install.components 对应
install(TARGETS libminimal_python
    LIBRARY DESTINATION libminimal COMPONENT python
    EXCLUDE_FROM_ALL
)
