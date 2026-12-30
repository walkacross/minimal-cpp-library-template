#include "bindings.h"

#include <libminimal/intermediate/config/project_config.h>

namespace libminimal_node {

using libminimal::intermediate::config::ProjectConfig;
using nlohmann::json;

// nlohmann::json <-> JavaScript objects, through JSON on the JavaScript side.
template <>
struct Convert<json> {
    static json from_js(const Napi::Value& value) {
        if (!value.IsObject() || value.IsArray() || value.IsFunction()) throw_expected(value, "an object");
        return json::parse(global_json(value.Env(), "stringify", value).As<Napi::String>().Utf8Value());
    }
    static Napi::Value to_js(Napi::Env env, const json& value) {
        return global_json(env, "parse", Napi::String::New(env, value.dump()));
    }

private:
    static Napi::Value global_json(Napi::Env env, const char* function, const Napi::Value& argument) {
        const auto object = env.Global().Get("JSON").As<Napi::Object>();
        return object.Get(function).As<Napi::Function>().Call(object, {argument});
    }
};

template <>
struct TypeTag<ProjectConfig> {
    static constexpr napi_type_tag value = make_type_tag(4);
};

template <>
struct Construct<ProjectConfig> {
    static std::shared_ptr<ProjectConfig> from_js(const Napi::CallbackInfo& info) {
        const auto integer = [&](std::size_t i, int fallback) {
            return info[i].IsUndefined() ? fallback : Convert<int>::from_js(info[i]);
        };
        return std::make_shared<ProjectConfig>(integer(0, 6), integer(1, 64), integer(2, 2),
                                               info[3].IsUndefined() ? 0.0 : Convert<double>::from_js(info[3]));
    }
};

namespace {

// Inherited from PretrainedConfig, so the deduced class would be the base class.
void save_pretrained(ProjectConfig& self, std::string save_directory) { self.save_pretrained(save_directory); }
void from_pretrained(ProjectConfig& self, std::string save_directory) { self.from_pretrained(save_directory); }
void from_json(ProjectConfig& self, json config_json) { self.from_json(config_json); }

}  // namespace

void bind_intermediate_config(Napi::Object intermediate) {
    Napi::Object m = define_namespace(intermediate, "config");

    using C = Class<ProjectConfig>;
    C::define(m, "ProjectConfig", {
        C::field<&ProjectConfig::model_type>("model_type"),
        C::field<&ProjectConfig::input_dim>("input_dim"),
        C::field<&ProjectConfig::hidden_size>("hidden_size"),
        C::field<&ProjectConfig::num_layers>("num_layers"),
        C::field<&ProjectConfig::dropout>("dropout"),
        C::field<&ProjectConfig::seq_length>("seq_length"),
        C::field<&ProjectConfig::min_epochs>("min_epochs"),
        C::field<&ProjectConfig::max_epochs>("max_epochs"),
        C::method<&ProjectConfig::to_json>("to_json"),
        C::chained_method<&from_json>("from_json"),
        C::method<&save_pretrained>("save_pretrained"),
        C::chained_method<&from_pretrained>("from_pretrained"),
    });
}

}  // namespace libminimal_node
