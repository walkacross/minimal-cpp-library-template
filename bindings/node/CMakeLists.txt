# 由 cmake-js 调用（npm install / npm run build:native）。
# cmake-js 传入 CMAKE_JS_INC（Node-API 与 node-addon-api 头文件）、CMAKE_JS_LIB 和 CMAKE_JS_SRC
if(NOT DEFINED CMAKE_JS_INC)
    message(FATAL_ERROR "LIBMINIMAL_BUILD_NODE needs cmake-js, run: npm run build:native")
endif()

# 每个 C++ 命名空间对应 src/ 下的一个文件
add_library(libminimal_node MODULE
    src/addon.cpp
    src/basics.cpp
    src/finance.cpp
    src/intermediate_config.cpp
    src/intermediate_data.cpp
    src/intermediate_data_container.cpp
    src/utility.cpp
    ${CMAKE_JS_SRC}
)

# 核心保持 C++14，绑定层单独使用 C++17
set_target_properties(libminimal_node PROPERTIES
    PREFIX      ""
    OUTPUT_NAME libminimal
    SUFFIX      ".node"
    CXX_STANDARD 17
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)
target_include_directories(libminimal_node SYSTEM PRIVATE ${CMAKE_JS_INC})
target_link_libraries(libminimal_node PRIVATE libminimal::libminimal ${CMAKE_JS_LIB})

# Node-API 8（Node 12.22+ / 14.17+ / 16+）：同一个二进制可用于之后的所有 Node 版本
target_compile_definitions(libminimal_node PRIVATE NAPI_VERSION=8 NAPI_CPP_EXCEPTIONS)

if(MSVC AND CMAKE_JS_NODELIB_DEF AND CMAKE_JS_NODELIB_TARGET)
    # Windows：由 .def 文件生成 node.lib
    execute_process(COMMAND ${CMAKE_AR} /def:${CMAKE_JS_NODELIB_DEF} /out:${CMAKE_JS_NODELIB_TARGET} ${CMAKE_STATIC_LINKER_FLAGS})
endif()
