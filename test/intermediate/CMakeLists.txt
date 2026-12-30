project(test_intermediate)

# source file path
set(TEST_PATH ${PROJECT_SOURCE_DIR})
set(GTEST_LIB gtest gtest_main)

# low_level_funcs test
add_executable(test_spreadsheet ${TEST_PATH}/test_spreadsheet.cpp)
target_link_libraries(test_spreadsheet PRIVATE libminimal ${GTEST_LIB})
add_test(NAME TestSpreadsheet COMMAND test_spreadsheet)

# data_reader test
add_executable(test_data_reader ${TEST_PATH}/test_data_reader.cpp)
target_link_libraries(test_data_reader PRIVATE libminimal ${GTEST_LIB})
add_test(NAME TestDataReader COMMAND test_data_reader)

# config test
add_executable(test_config ${TEST_PATH}/test_config.cpp)
target_link_libraries(test_config PRIVATE libminimal ${GTEST_LIB})
add_test(NAME TestConfig COMMAND test_config)
