#include <gtest/gtest.h>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <libminimal/domain_knowledge/finance/portfolio_analysis/portfolio.h>
#include <libminimal/domain_knowledge/finance/risk.h>

using libminimal::finance::Portfolio;
using libminimal::finance::Risk;
using libminimal::finance::Stock;

TEST(Risk, RejectsBenchmarkOfDifferentLength) {
    EXPECT_THROW(Risk({0.1, 0.2, 0.3}, {0.1}), std::invalid_argument);
}

TEST(Risk, RejectsUnknownFrequency) {
    EXPECT_THROW(Risk({0.1, 0.2}, {}, 0.0, "hourly"), std::invalid_argument);
    EXPECT_THROW(Risk({0.1, 0.2}, {}, 0.0, ""), std::invalid_argument);
}

TEST(Stock, SymbolOfSingleRow) {
    Stock stock({"2020-01-01"}, {"10"}, {"12"}, {"9"}, {"11"}, {"100"}, {"AAPL"});
    EXPECT_EQ(stock.getSymbol(), "AAPL");
}

TEST(Stock, SymbolOfEmptyStock) {
    Stock stock({}, {}, {}, {}, {}, {}, {});
    EXPECT_THROW(stock.getSymbol(), std::out_of_range);
}

// Portfolio talks to the user through std::cin and std::cout and reads
// ./data/<symbol>_data.csv; CTest runs this in the directory of the example.
class TestPortfolio : public ::testing::Test {
protected:
    std::istringstream input;
    std::ostringstream output;
    std::streambuf* original_cin = std::cin.rdbuf(input.rdbuf());
    std::streambuf* original_cout = std::cout.rdbuf(output.rdbuf());

    void type(const std::string& text) {
        std::cin.clear();
        input.clear();
        input.str(text);
    }

    void TearDown() override {
        std::cin.rdbuf(original_cin);
        std::cout.rdbuf(original_cout);
        std::cin.clear();
    }
};

TEST_F(TestPortfolio, StockOutlivesItsRemoval) {
    Portfolio portfolio;
    type("AAPL\n");
    portfolio.AddStock();
    const std::shared_ptr<Stock> stock = portfolio.getStock(0);

    type("1\n");
    portfolio.RemoveStock();
    EXPECT_TRUE(portfolio.isEmpty());
    EXPECT_EQ(stock->getSymbol(), "AAPL");
}

TEST_F(TestPortfolio, RemoveIgnoresNumbersOutOfRange) {
    Portfolio portfolio;
    type("AAPL\n");
    portfolio.AddStock();

    for (const char* number : {"0\n", "2\n"}) {
        type(number);
        portfolio.RemoveStock();
        EXPECT_EQ(portfolio.getStock(0)->getSymbol(), "AAPL") << number;
        EXPECT_FALSE(portfolio.isEmpty()) << number;
    }
}
