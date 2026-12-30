#include "bindings.h"

#include <sstream>

#include <libminimal/intermediate/data_container/spreadsheet/select.h>
#include <libminimal/intermediate/data_container/spreadsheet/spreadsheet.h>

namespace libminimal_node {

using namespace libminimal::intermediate::data_container;

template <> struct TypeTag<Spreadsheet>     { static constexpr napi_type_tag value = make_type_tag(5); };
template <> struct TypeTag<Select_Contains> { static constexpr napi_type_tag value = make_type_tag(6); };
template <> struct TypeTag<Select_Not>      { static constexpr napi_type_tag value = make_type_tag(7); };
template <> struct TypeTag<Select_And>      { static constexpr napi_type_tag value = make_type_tag(8); };
template <> struct TypeTag<Select_Or>       { static constexpr napi_type_tag value = make_type_tag(9); };

// Selections are held by std::shared_ptr on both sides: a Spreadsheet or a
// combinator keeps its operands alive after JavaScript has dropped them.
using Operand = std::shared_ptr<Select>;

template <>
struct Convert<Operand> {
    static Operand from_js(const Napi::Value& value) {
        return first_match<Select_Contains, Select_Not, Select_And, Select_Or>(value);
    }

private:
    template <class First, class... Rest>
    static Operand first_match(const Napi::Value& value) {
        if (Class<First>::is_instance(value)) return Class<First>::get_shared(value);
        if constexpr (sizeof...(Rest) > 0) {
            return first_match<Rest...>(value);
        } else {
            throw_expected(value, "a Select");
        }
    }
};

template <>
struct Convert<std::shared_ptr<Spreadsheet>> {
    static std::shared_ptr<Spreadsheet> from_js(const Napi::Value& value) {
        if (!Class<Spreadsheet>::is_instance(value)) throw_expected(value, "a Spreadsheet");
        return Class<Spreadsheet>::get_shared(value);
    }
};

template <>
struct Construct<Spreadsheet> {
    static std::shared_ptr<Spreadsheet> from_js(const Napi::CallbackInfo&) { return std::make_shared<Spreadsheet>(); }
};

template <>
struct Construct<Select_Contains> {
    static std::shared_ptr<Select_Contains> from_js(const Napi::CallbackInfo& info) {
        const auto sheet = Convert<std::shared_ptr<Spreadsheet>>::from_js(info[0]);
        return std::make_shared<Select_Contains>(sheet.get(), Convert<std::string>::from_js(info[1]),
                                                 Convert<std::string>::from_js(info[2]));
    }
};

template <>
struct Construct<Select_Not> {
    static std::shared_ptr<Select_Not> from_js(const Napi::CallbackInfo& info) {
        return std::make_shared<Select_Not>(Convert<Operand>::from_js(info[0]));
    }
};

template <>
struct Construct<Select_And> {
    static std::shared_ptr<Select_And> from_js(const Napi::CallbackInfo& info) {
        return std::make_shared<Select_And>(Convert<Operand>::from_js(info[0]), Convert<Operand>::from_js(info[1]));
    }
};

template <>
struct Construct<Select_Or> {
    static std::shared_ptr<Select_Or> from_js(const Napi::CallbackInfo& info) {
        return std::make_shared<Select_Or>(Convert<Operand>::from_js(info[0]), Convert<Operand>::from_js(info[1]));
    }
};

namespace {

template <class T>
bool select_row(T& self, std::shared_ptr<Spreadsheet> sheet, int row) {
    return static_cast<const Select&>(self).select(sheet.get(), row);
}

bool select_string(Select_Contains& self, std::string s) { return self.select(s); }

Napi::Value select_contains(const Napi::CallbackInfo& info, Select_Contains& self) {
    if (info.Length() < 2) return Member<&select_string>::invoke(info, self);
    return Member<&select_row<Select_Contains>>::invoke(info, self);
}

std::string cell_data(Spreadsheet& self, int row, int column) { return self.cell_data(row, column); }

// C++ writes through the returned reference: sheet.cell_data(row, column) = value
void set_cell_data(Spreadsheet& self, int row, int column, std::string value) {
    self.cell_data(row, column) = std::move(value);
}

std::string print_selection(Spreadsheet& self) {
    std::ostringstream out;
    self.print_selection(out);
    return out.str();
}

Napi::Value set_selection(const Napi::CallbackInfo& info, Spreadsheet& self) {
    // null selects every row again
    self.set_selection(info[0].IsNull() ? nullptr : Convert<Operand>::from_js(info[0]));
    return info.Env().Undefined();
}

template <class T>
void define_combinator(Napi::Object target, const char* name) {
    Class<T>::define(target, name, {Class<T>::template method<&select_row<T>>("select")});
}

}  // namespace

void bind_intermediate_data_container(Napi::Object intermediate) {
    Napi::Object m = define_namespace(intermediate, "data_container");

    using S = Class<Spreadsheet>;
    S::define(m, "Spreadsheet", {
        S::method<&cell_data>("cell_data"),
        S::method<&set_cell_data>("set_cell_data"),
        S::overloaded_method<&set_selection>("set_selection"),
        S::method<&print_selection>("print_selection"),
        S::method<&Spreadsheet::clear>("clear"),
        S::method<&Spreadsheet::set_column_names>("set_column_names"),
        S::method<&Spreadsheet::add_row>("add_row"),
        S::method<&Spreadsheet::get_column_by_name>("get_column_by_name"),
    });

    Class<Select_Contains>::define(m, "Select_Contains",
                                   {Class<Select_Contains>::overloaded_method<&select_contains>("select")});
    define_combinator<Select_Not>(m, "Select_Not");
    define_combinator<Select_And>(m, "Select_And");
    define_combinator<Select_Or>(m, "Select_Or");
}

}  // namespace libminimal_node
