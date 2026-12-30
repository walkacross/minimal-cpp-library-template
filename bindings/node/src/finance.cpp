#include "bindings.h"

#include <libminimal/domain_knowledge/finance/portfolio_analysis/stock.h>
#include <libminimal/domain_knowledge/finance/risk.h>

namespace libminimal_node {

using libminimal::finance::Risk;
using libminimal::finance::Stock;

template <>
struct TypeTag<Risk> {
    static constexpr napi_type_tag value = make_type_tag(2);
};

template <>
struct Construct<Risk> {
    static std::shared_ptr<Risk> from_js(const Napi::CallbackInfo& info) {
        using Series = std::vector<double>;
        // Default values are not part of a C++ function type, so they are repeated here.
        return std::make_shared<Risk>(Convert<Series>::from_js(info[0]), Convert<Series>::from_js(info[1]),
                                      info[2].IsUndefined() ? 0.0 : Convert<double>::from_js(info[2]),
                                      info[3].IsUndefined() ? "daily" : Convert<std::string>::from_js(info[3]));
    }
};

template <>
struct TypeTag<Stock> {
    static constexpr napi_type_tag value = make_type_tag(3);
};

template <>
struct Construct<Stock> {
    static std::shared_ptr<Stock> from_js(const Napi::CallbackInfo& info) {
        const auto column = [&](std::size_t i) { return Convert<std::vector<std::string>>::from_js(info[i]); };
        return std::make_shared<Stock>(column(0), column(1), column(2), column(3), column(4), column(5), column(6));
    }
};

namespace {

// JavaScript has no overloads: choose by the number of arguments.
Napi::Value getPercentageChange(const Napi::CallbackInfo& info, Stock& self) {
    if (info.Length() < 2) {
        return Member<static_cast<double (Stock::*)(int)>(&Stock::getPercentageChange)>::invoke(info, self);
    }
    return Member<static_cast<double (Stock::*)(int, int)>(&Stock::getPercentageChange)>::invoke(info, self);
}

}  // namespace

void bind_finance(Napi::Object root) {
    // Portfolio, CheckSymbol and CheckDate read from std::cin and are
    // intentionally not bound, see docs/bindings.md.
    Napi::Object m = define_namespace(root, "finance");

    using R = Class<Risk>;
    R::define(m, "Risk", {
        R::method<&Risk::return_rate>("return_rate"),
        R::method<&Risk::benchmark_return>("benchmark_return"),
        R::method<&Risk::annual_return>("annual_return"),
        R::method<&Risk::benchmark_annual_return>("benchmark_annual_return"),
        R::method<&Risk::volatility>("volatility"),
        R::method<&Risk::benchmark_volatility>("benchmark_volatility"),
        R::method<&Risk::max_drawdown>("max_drawdown"),
        R::method<&Risk::all_performance>("all_performance"),
        R::method<&Risk::excess_return>("excess_return"),
        R::method<&Risk::excess_annual_return>("excess_annual_return"),
        R::method<&Risk::excess_volatility>("excess_volatility"),
        R::method<&Risk::excess_max_drawdown>("excess_max_drawdown"),
        R::method<&Risk::calculate_mean>("calculate_mean"),
        R::method<&Risk::calculate_variance>("calculate_variance"),
        R::method<&Risk::calculate_max_drawdown>("calculate_max_drawdown"),
        R::method<&Risk::returns_to_price>("returns_to_price"),
    });

    using S = Class<Stock>;
    S::define(m, "Stock", {
        S::method<&Stock::getStockPrice>("getStockPrice"),
        S::method<&Stock::isValidDate>("isValidDate"),
        S::method<&Stock::isValidSymbol>("isValidSymbol"),
        S::method<&Stock::getDate>("getDate"),
        S::method<&Stock::getOpen>("getOpen"),
        S::method<&Stock::getHigh>("getHigh"),
        S::method<&Stock::getLow>("getLow"),
        S::method<&Stock::getClose>("getClose"),
        S::method<&Stock::getVolume>("getVolume"),
        S::method<&Stock::printStockInformation>("printStockInformation"),
        S::overloaded_method<&getPercentageChange>("getPercentageChange"),
        S::method<&Stock::getSymbol>("getSymbol"),
    });
}

}  // namespace libminimal_node
