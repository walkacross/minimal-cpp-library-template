#include "bindings.h"

#include <libminimal/intermediate/config/project_config.h>

using libminimal::intermediate::config::PretrainedConfig;
using libminimal::intermediate::config::ProjectConfig;
using nlohmann::json;

namespace {

// nlohmann::json <-> Python objects, through the json module on the Python side.
py::object to_python(const json& value) {
    return py::module_::import("json").attr("loads")(value.dump());
}

json from_python(const py::object& value) {
    return json::parse(py::module_::import("json").attr("dumps")(value).cast<std::string>());
}

} // namespace

void bind_intermediate_config(py::module_& intermediate) {
    py::module_ m = intermediate.def_submodule("config");

    // Abstract in C++, so there is no constructor. `reference` makes the
    // methods that return *this hand back the same Python object.
    py::class_<PretrainedConfig>(m, "PretrainedConfig")
        .def("to_json", [](PretrainedConfig& self) { return to_python(self.to_json()); })
        .def("from_json", [](PretrainedConfig& self, const py::dict& config_json) -> PretrainedConfig& {
                 return self.from_json(from_python(config_json));
             }, py::arg("config_json"), py::return_value_policy::reference, "Update in place and return self.")
        .def("save_pretrained", &PretrainedConfig::save_pretrained, py::arg("save_directory"),
             "Write pretrained_config.json into an existing directory.")
        .def("from_pretrained", &PretrainedConfig::from_pretrained, py::arg("save_directory"),
             py::return_value_policy::reference, "Load pretrained_config.json in place and return self.");

    py::class_<ProjectConfig, PretrainedConfig>(m, "ProjectConfig")
        .def(py::init<int, int, int, double>(), py::arg("input_dim") = 6, py::arg("hidden_size") = 64,
             py::arg("num_layers") = 2, py::arg("dropout") = 0.0)
        .def_readwrite("model_type", &ProjectConfig::model_type)
        .def_readwrite("input_dim", &ProjectConfig::input_dim)
        .def_readwrite("hidden_size", &ProjectConfig::hidden_size)
        .def_readwrite("num_layers", &ProjectConfig::num_layers)
        .def_readwrite("dropout", &ProjectConfig::dropout)
        .def_readwrite("seq_length", &ProjectConfig::seq_length)
        .def_readwrite("min_epochs", &ProjectConfig::min_epochs)
        .def_readwrite("max_epochs", &ProjectConfig::max_epochs);
}
