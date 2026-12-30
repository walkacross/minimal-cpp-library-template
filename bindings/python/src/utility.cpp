#include "bindings.h"

#include <pybind11/stl.h>

#include <libminimal/utility.h>

void bind_utility(py::module_& root) {
    py::module_ m = root.def_submodule("utility");

    m.def("vector2vector", &libminimal::utility::vector2vector, py::arg("tensor"), py::arg("number"),
          "Multiply every element of tensor by number.");
}
