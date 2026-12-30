#include "bindings.h"

PYBIND11_MODULE(_libminimal, m) {
    // The extension is an implementation detail of the `libminimal` package.
    // Naming it after the package gives submodules and classes their public
    // name ("libminimal.finance.Risk") and makes `import libminimal.finance` work.
    m.attr("__name__") = "libminimal";
    m.attr("__version__") = LIBMINIMAL_VERSION;

    bind_basics(m);
    bind_finance(m);
    bind_utility(m);

    py::module_ intermediate = m.def_submodule("intermediate");
    bind_intermediate_config(intermediate);
    bind_intermediate_data(intermediate);
    bind_intermediate_data_container(intermediate);
}
