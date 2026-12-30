// Checks the core against bindings/contract/golden.json. The Python and
// TypeScript test suites read the same file, so all three languages are held
// to the same expected values.
#include <gtest/gtest.h>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include <libminimal/libminimal.h>
#include <libminimal/domain_knowledge_funcs.h>

namespace {

const std::string SOURCE_DIR = LIBMINIMAL_SOURCE_DIR;

nlohmann::json load_golden() {
    std::ifstream file(SOURCE_DIR + "/bindings/contract/golden.json");
    return nlohmann::json::parse(file);
}

} // namespace

class TestContract : public ::testing::Test {
protected:
    nlohmann::json golden = load_golden();
};

TEST_F(TestContract, basics) {
    for (const auto& c : golden["add"]) {
        EXPECT_EQ(libminimal::basics::add(c["args"][0], c["args"][1]), c["expected"].get<int>());
    }
    for (const auto& c : golden["check_anormaly"]) {
        EXPECT_EQ(libminimal::basics::check_anormaly(c["args"][0], c["args"][1]), c["expected"].get<bool>());
    }
    for (const auto& c : golden["try_ouptut_is_tuple"]) {
        const auto output = libminimal::basics::try_ouptut_is_tuple(c["args"][0], c["args"][1]);
        EXPECT_EQ(std::get<0>(output), c["expected"][0].get<int>());
        EXPECT_EQ(std::get<1>(output), c["expected"][1].get<int>());
    }
}

TEST_F(TestContract, vector2vector) {
    for (const auto& c : golden["vector2vector"]) {
        const auto input = c["args"][0].get<std::vector<double>>();
        EXPECT_EQ(libminimal::utility::vector2vector(input, c["args"][1]), c["expected"].get<std::vector<double>>());
    }
}

TEST_F(TestContract, read_trading_data) {
    const auto& expected = golden["read_trading_data"];
    const auto rows = libminimal::intermediate::data::read_trading_data(SOURCE_DIR + "/" + expected["path"].get<std::string>());
    ASSERT_EQ(rows.size(), expected["row_count"].get<std::size_t>());
    EXPECT_EQ(rows.begin()->first, expected["first_key"].get<std::string>());
    EXPECT_DOUBLE_EQ(std::get<0>(rows.begin()->second), expected["first_row"][0].get<double>());
    EXPECT_DOUBLE_EQ(std::get<5>(rows.begin()->second), expected["first_row"][5].get<double>());
}

TEST_F(TestContract, risk) {
    for (const auto& c : golden["risk"]) {
        SCOPED_TRACE(c["name"].get<std::string>());
        const auto& args = c["args"];
        libminimal::finance::Risk risk(args[0].get<std::vector<double>>(), args[1].get<std::vector<double>>(),
                                       args[2].get<double>(), args[3].get<std::string>());
        const auto actual = risk.all_performance();
        const auto expected = c["all_performance"].get<std::map<std::string, double>>();
        ASSERT_EQ(actual.size(), expected.size());
        for (const auto& item : expected) {
            EXPECT_NEAR(actual.at(item.first), item.second, 1e-12 + 1e-9 * std::abs(item.second)) << item.first;
        }
    }
}
