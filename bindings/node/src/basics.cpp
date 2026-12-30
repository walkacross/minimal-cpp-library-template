#include "bindings.h"

#include <libminimal/basics_funcs.h>

namespace libminimal_node {

namespace basics = libminimal::basics;
using basics::NaiveClass;

template <>
struct TypeTag<NaiveClass> {
    static constexpr napi_type_tag value = make_type_tag(1);
};

template <>
struct Construct<NaiveClass> {
    static std::shared_ptr<NaiveClass> from_js(const Napi::CallbackInfo& info) {
        if (info.Length() == 0) return std::make_shared<NaiveClass>();
        return std::make_shared<NaiveClass>(Convert<std::vector<double>>::from_js(info[0]), Convert<int>::from_js(info[1]));
    }
};

namespace {

Napi::Value get_clock_rate(const Napi::CallbackInfo& info) {
    return Convert<int>::to_js(info.Env(), libminimal::global::clock_rate);
}

void set_clock_rate(const Napi::CallbackInfo& info) { libminimal::global::clock_rate = Convert<int>::from_js(info[0]); }

}  // namespace

void bind_basics(Napi::Object root) {
    Napi::Object m = define_namespace(root, "basics");
    define<&basics::add>(m, "add");
    define<&basics::check_anormaly>(m, "check_anormaly");
    define<&basics::try_ouptut_is_tuple>(m, "try_ouptut_is_tuple");
    Class<NaiveClass>::define(m, "NaiveClass", {Class<NaiveClass>::method<&NaiveClass::show>("show")});

    Napi::Object external = define_namespace(root, "external");
    define<&libminimal::external::understand_external_internal_linkage>(external, "understand_external_internal_linkage");

    // Named global_ because `global` is a keyword in Python; the names are the same in both languages.
    Napi::Object global = define_namespace(root, "global_");
    global.DefineProperty(
        Napi::PropertyDescriptor::Accessor<&get_clock_rate, &set_clock_rate>("clock_rate", napi_enumerable));
}

}  // namespace libminimal_node
