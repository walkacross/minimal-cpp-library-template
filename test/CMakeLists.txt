# unittest case for c++
project(unittest)

# source file path
set(TEST_PATH ${PROJECT_SOURCE_DIR})
set(GTEST_LIB gtest gtest_main)

# low_level_funcs test
add_executable(testLowLevelFunc ${TEST_PATH}/test_low_level_funcs.cpp)
target_link_libraries(testLowLevelFunc PRIVATE libminimal ${GTEST_LIB})
add_test(NAME TestLowLevelFuncs COMMAND testLowLevelFunc)

# 三端共用的测试向量：C++、Python、TypeScript 读取同一份 golden.json
add_executable(test_contract ${TEST_PATH}/test_contract.cpp)
target_link_libraries(test_contract PRIVATE libminimal ${GTEST_LIB})
target_compile_definitions(test_contract PRIVATE LIBMINIMAL_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME TestContract COMMAND test_contract)

# finance test，工作目录是 portfolio 示例所在目录，Portfolio 从 ./data/ 读取文件
add_executable(test_finance ${TEST_PATH}/test_finance.cpp)
target_link_libraries(test_finance PRIVATE libminimal ${GTEST_LIB})
add_test(NAME TestFinance COMMAND test_finance
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/example/domain_knowledge/finance/portfolio_analysis)

add_subdirectory(intermediate)
