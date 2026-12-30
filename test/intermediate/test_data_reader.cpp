#include <gtest/gtest.h>
#include <fstream>
#include <stdexcept>
#include <string>
#include <libminimal/libminimal.h>

using libminimal::intermediate::data::read_trading_data;

namespace {

const std::string HEADER = "Date,Open,High,Low,Close,Adj Close,Volume\n";

std::string write_csv(const std::string& name, const std::string& body) {
    std::ofstream(name, std::ios::binary) << HEADER << body;
    return name;
}

// The message must name the file and line, so that bad data can be located.
void expect_error_at(const std::string& path, const std::string& position) {
    try {
        read_trading_data(path);
        FAIL() << "expected std::runtime_error";
    } catch (const std::runtime_error& e) {
        EXPECT_NE(std::string(e.what()).find(position), std::string::npos) << e.what();
    }
}

} // namespace

TEST(ReadTradingData, SkipsBlankLinesAndAcceptsCrlf) {
    const auto path = write_csv("blank_lines.csv", "2020-01-01,1,2,3,4,5,6\r\n\r\n\n2020-01-02,1,2,3,4,5,7\n\n");
    const auto rows = read_trading_data(path);
    ASSERT_EQ(rows.size(), 2u);
    EXPECT_DOUBLE_EQ(std::get<5>(rows.at("2020-01-01")), 6.0);
    EXPECT_DOUBLE_EQ(std::get<5>(rows.at("2020-01-02")), 7.0);
}

TEST(ReadTradingData, ReportsMissingColumns) {
    expect_error_at(write_csv("missing_columns.csv", "2020-01-01,1,2,3,4,5,6\n2020-01-02,1,2\n"), "missing_columns.csv:3");
}

TEST(ReadTradingData, ReportsInvalidNumbers) {
    expect_error_at(write_csv("not_a_number.csv", "2020-01-01,1,2,null,4,5,6\n"), "not_a_number.csv:2");
    expect_error_at(write_csv("trailing_text.csv", "2020-01-01,1,2,3abc,4,5,6\n"), "trailing_text.csv:2");
}

TEST(ReadTradingData, ReportsMissingFile) {
    EXPECT_THROW(read_trading_data("does_not_exist.csv"), std::runtime_error);
}
