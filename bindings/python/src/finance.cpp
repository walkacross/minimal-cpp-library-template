#include "bindings.h"

#include <pybind11/iostream.h>
#include <pybind11/stl.h>

#include <libminimal/domain_knowledge/finance/portfolio_analysis/stock.h>
#include <libminimal/domain_knowledge/finance/risk.h>

using libminimal::finance::Risk;
using libminimal::finance::Stock;
using redirect_stdout = py::call_guard<py::scoped_ostream_redirect>;

void bind_finance(py::module_& root) {
    // Portfolio, CheckSymbol and CheckDate read from std::cin and are
    // intentionally not bound, see docs/bindings.md.
    py::module_ m = root.def_submodule("finance");

    py::class_<Risk>(m, "Risk")
        .def(py::init<std::vector<double>, std::vector<double>, double, std::string>(),
             py::arg("returns"), py::arg("benchmark_returns"), py::arg("risk_free_rate") = 0.0,
             py::arg("frequency") = "daily",
             "benchmark_returns must be empty or as long as returns. frequency is 'daily', 'weekly', "
             "'monthly' or 'yearly'.")
        .def("return_rate", &Risk::return_rate)
        .def("benchmark_return", &Risk::benchmark_return)
        .def("annual_return", &Risk::annual_return)
        .def("benchmark_annual_return", &Risk::benchmark_annual_return)
        .def("volatility", &Risk::volatility)
        .def("benchmark_volatility", &Risk::benchmark_volatility)
        .def("max_drawdown", &Risk::max_drawdown)
        .def("all_performance", &Risk::all_performance)
        .def("excess_return", &Risk::excess_return)
        .def("excess_annual_return", &Risk::excess_annual_return)
        .def("excess_volatility", &Risk::excess_volatility)
        .def("excess_max_drawdown", &Risk::excess_max_drawdown)
        .def("calculate_mean", &Risk::calculate_mean, py::arg("v"))
        .def("calculate_variance", &Risk::calculate_variance, py::arg("v"))
        .def("calculate_max_drawdown", &Risk::calculate_max_drawdown, py::arg("price"))
        .def("returns_to_price", &Risk::returns_to_price, py::arg("v"));

    using Column = std::vector<std::string>;
    py::class_<Stock>(m, "Stock")
        .def(py::init<Column, Column, Column, Column, Column, Column, Column>(),
             py::arg("date"), py::arg("open"), py::arg("high"), py::arg("low"), py::arg("close"), py::arg("volume"),
             py::arg("symbol"))
        .def("getStockPrice", &Stock::getStockPrice)
        .def("isValidDate", &Stock::isValidDate, py::arg("date"))
        .def("isValidSymbol", &Stock::isValidSymbol, py::arg("symbol"))
        .def("getDate", &Stock::getDate, py::arg("day"), redirect_stdout())
        .def("getOpen", &Stock::getOpen, py::arg("day"))
        .def("getHigh", &Stock::getHigh, py::arg("day"))
        .def("getLow", &Stock::getLow, py::arg("day"))
        .def("getClose", &Stock::getClose, py::arg("day"))
        .def("getVolume", &Stock::getVolume, py::arg("day"))
        .def("printStockInformation", &Stock::printStockInformation, py::arg("day"), redirect_stdout())
        .def("getPercentageChange", py::overload_cast<int, int>(&Stock::getPercentageChange), py::arg("day1"),
             py::arg("day2"), "Change from the close of day1 to the close of day2.")
        .def("getPercentageChange", py::overload_cast<int>(&Stock::getPercentageChange), py::arg("day"),
             "Change from open to close within one day.")
        .def("getSymbol", &Stock::getSymbol);
}
