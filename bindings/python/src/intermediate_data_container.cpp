#include "bindings.h"

#include <sstream>

#include <pybind11/stl.h>

#include <libminimal/intermediate/data_container/spreadsheet/select.h>
#include <libminimal/intermediate/data_container/spreadsheet/spreadsheet.h>

using namespace libminimal::intermediate::data_container;

void bind_intermediate_data_container(py::module_& intermediate) {
    py::module_ m = intermediate.def_submodule("data_container");

    // Selections are held by std::shared_ptr on both sides: a Spreadsheet or a
    // combinator keeps its operands alive after Python has dropped them.
    // Spreadsheet arguments are taken by reference so that None is rejected.
    py::class_<Spreadsheet> spreadsheet(m, "Spreadsheet");

    py::class_<Select, std::shared_ptr<Select>>(m, "Select")
        .def("select", [](const Select& self, const Spreadsheet& sheet, int row) { return self.select(&sheet, row); },
             py::arg("sheet"), py::arg("row"));

    // A method defined on a subclass hides the overloads of its base class in
    // Python, just like in C++, so both overloads are listed here.
    py::class_<Select_Column, Select, std::shared_ptr<Select_Column>>(m, "Select_Column")
        .def("select", [](const Select_Column& self, const Spreadsheet& sheet, int row) {
                 return self.select(&sheet, row);
             }, py::arg("sheet"), py::arg("row"))
        .def("select", [](const Select_Column& self, const std::string& s) { return self.select(s); }, py::arg("s"));

    py::class_<Select_Contains, Select_Column, std::shared_ptr<Select_Contains>>(m, "Select_Contains")
        .def(py::init([](const Spreadsheet& sheet, const std::string& colNam, const std::string& sstr) {
                 return std::make_shared<Select_Contains>(&sheet, colNam, sstr);
             }), py::arg("sheet"), py::arg("colNam"), py::arg("sstr"));

    using Operand = std::shared_ptr<Select>;
    py::class_<Select_Not, Select, std::shared_ptr<Select_Not>>(m, "Select_Not")
        .def(py::init<Operand>(), py::arg("var").none(false));
    py::class_<Select_And, Select, std::shared_ptr<Select_And>>(m, "Select_And")
        .def(py::init<Operand, Operand>(), py::arg("var1").none(false), py::arg("var2").none(false));
    py::class_<Select_Or, Select, std::shared_ptr<Select_Or>>(m, "Select_Or")
        .def(py::init<Operand, Operand>(), py::arg("var1").none(false), py::arg("var2").none(false));

    spreadsheet
        .def(py::init<>())
        .def("cell_data", [](const Spreadsheet& self, int row, int column) { return self.cell_data(row, column); },
             py::arg("row"), py::arg("column"))
        // C++ writes through the returned reference: sheet.cell_data(row, column) = value
        .def("set_cell_data", [](Spreadsheet& self, int row, int column, std::string value) {
                 self.cell_data(row, column) = std::move(value);
             }, py::arg("row"), py::arg("column"), py::arg("value"))
        .def("set_selection", &Spreadsheet::set_selection, py::arg("new_select").none(true),
             "Pass None to select every row again.")
        .def("print_selection", [](const Spreadsheet& self) {
                 std::ostringstream out;
                 self.print_selection(out);
                 return out.str();
             }, "Return what the C++ version writes to its output stream.")
        .def("clear", &Spreadsheet::clear)
        .def("set_column_names", &Spreadsheet::set_column_names, py::arg("names"))
        .def("add_row", &Spreadsheet::add_row, py::arg("row_data"))
        .def("get_column_by_name", &Spreadsheet::get_column_by_name, py::arg("name"), "Return -1 if there is no such column.");
}
