#pragma once

#include <pybind11/pybind11.h>

namespace py = pybind11;

// One function per C++ namespace, each defined in the file of the same name.
void bind_basics(py::module_& root);
void bind_finance(py::module_& root);
void bind_utility(py::module_& root);
void bind_intermediate_config(py::module_& intermediate);
void bind_intermediate_data(py::module_& intermediate);
void bind_intermediate_data_container(py::module_& intermediate);
