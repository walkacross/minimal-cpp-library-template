#include "bindings.h"

#include <pybind11/stl.h>

#include <libminimal/intermediate/data_io/data_reader.h>

void bind_intermediate_data(py::module_& intermediate) {
    py::module_ m = intermediate.def_submodule("data");

    // Reading and parsing touches no Python object, so other threads may run.
    m.def("read_trading_data", &libminimal::intermediate::data::read_trading_data, py::arg("file_path"),
          py::call_guard<py::gil_scoped_release>(),
          "Return {date: (open, high, low, close, adj_close, volume)}. Raises RuntimeError with the file and line "
          "number if the file cannot be read or parsed.");
}
