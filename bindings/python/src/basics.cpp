#include "bindings.h"

#include <pybind11/iostream.h>
#include <pybind11/stl.h>

#include <libminimal/basics_funcs.h>

namespace basics = libminimal::basics;

// Anything that prints to std::cout is forwarded to sys.stdout, so that it
// shows up in notebooks and can be captured like any other Python output.
using redirect_stdout = py::call_guard<py::scoped_ostream_redirect>;

namespace {

// Gives the C++ global variable a scope that Python can read and assign.
struct GlobalScope {};

} // namespace

void bind_basics(py::module_& root) {
    py::module_ m = root.def_submodule("basics");

    m.def("add", &basics::add, py::arg("a"), py::arg("b"));
    m.def("check_anormaly", &basics::check_anormaly, py::arg("a"), py::arg("b"), "Return True if a equals b.");
    m.def("try_ouptut_is_tuple", &basics::try_ouptut_is_tuple, py::arg("a"), py::arg("b"), "Return (a + b, a - b).");

    py::class_<basics::NaiveClass>(m, "NaiveClass")
        .def(py::init<>())
        .def(py::init<const std::vector<double>&, int>(), py::arg("a_double_vector"), py::arg("a_int_var"),
             "Raises ValueError if a_double_vector has fewer than 3 elements.")
        .def("show", &basics::NaiveClass::show, redirect_stdout());

    py::module_ external = root.def_submodule("external");
    external.def("understand_external_internal_linkage", &libminimal::external::understand_external_internal_linkage,
                 py::arg("a"), redirect_stdout());

    // `global` is a Python keyword, hence the trailing underscore (PEP 8).
    py::class_<GlobalScope>(root, "global_")
        .def_readwrite_static("clock_rate", &libminimal::global::clock_rate);
}
