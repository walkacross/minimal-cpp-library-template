#pragma once

// Turns C++ functions and classes into JavaScript ones. The argument and
// return types are deduced, so that a binding file only lists names:
//
//   define<&basics::add>(exports, "add");
//   Class<Risk>::define(exports, "Risk", {Class<Risk>::method<&Risk::volatility>("volatility")});

#include <memory>

#include "convert.h"

namespace libminimal_node {

// Converts the arguments left to right and calls f. A missing argument is
// `undefined`, which Convert rejects.
template <class R, class... A, class F, std::size_t... I>
Napi::Value call(const Napi::CallbackInfo& info, F&& f, std::index_sequence<I...>) {
    const Napi::Env env = info.Env();
    return translate_exceptions(env, [&]() -> Napi::Value {
        std::tuple<std::decay_t<A>...> args{Convert<std::decay_t<A>>::from_js(info[I])...};
        if constexpr (std::is_void_v<R>) {
            f(std::get<I>(args)...);
            return env.Undefined();
        } else {
            return Convert<std::decay_t<R>>::to_js(env, f(std::get<I>(args)...));
        }
    });
}

// --- free functions ---------------------------------------------------------

template <auto Function>
struct FreeFunction;

template <class R, class... A, R (*Function)(A...)>
struct FreeFunction<Function> {
    static Napi::Value invoke(const Napi::CallbackInfo& info) {
        return call<R, A...>(info, Function, std::index_sequence_for<A...>{});
    }
};

template <auto Function>
void define(Napi::Object target, const char* name) {
    target.Set(name, Napi::Function::New<&FreeFunction<Function>::invoke>(target.Env(), name));
}

// Creates the object that stands for a C++ namespace.
inline Napi::Object define_namespace(Napi::Object parent, const char* name) {
    auto object = Napi::Object::New(parent.Env());
    parent.Set(name, object);
    return object;
}

// --- classes ----------------------------------------------------------------

// Specialize both for every bound class:
//   type_tag  identifies the C++ type behind a JavaScript object. Checking it is
//             what makes passing the wrong object a TypeError instead of a crash.
//   Construct creates the C++ object from the constructor arguments.
template <class T>
struct TypeTag;

template <class T>
struct Construct;

// High half: random, unique to this addon. Low half: unique per class.
constexpr napi_type_tag make_type_tag(uint64_t id) { return {0x9d3f1c62b7a84e05ULL, id}; }

template <auto Method>
struct Member;

template <class T>
class Class : public Napi::ObjectWrap<Class<T>> {
    using Base = Napi::ObjectWrap<Class<T>>;

public:
    using Descriptor = Napi::ClassPropertyDescriptor<Class<T>>;

    explicit Class(const Napi::CallbackInfo& info)
        : Base(info), value_(translate_exceptions(info.Env(), [&] { return Construct<T>::from_js(info); })) {
        info.This().template As<Napi::Object>().TypeTag(&TypeTag<T>::value);
    }

    static void define(Napi::Object target, const char* name, const std::vector<Descriptor>& members) {
        target.Set(name, Base::DefineClass(target.Env(), name, members));
    }

    // Method is a member function, or a free function taking T& as its first parameter.
    template <auto Method>
    static Descriptor method(const char* name) {
        return Base::template InstanceMethod<&Class::template invoke<Method>>(name, napi_default_method);
    }

    // Like method, for C++ methods that return *this: returns the same JavaScript object.
    template <auto Method>
    static Descriptor chained_method(const char* name) {
        return Base::template InstanceMethod<&Class::template invoke_chained<Method>>(name, napi_default_method);
    }

    // Dispatcher is Napi::Value(const Napi::CallbackInfo&, T&), for methods that
    // have to look at the arguments first, such as overloads.
    template <auto Dispatcher>
    static Descriptor overloaded_method(const char* name) {
        return Base::template InstanceMethod<&Class::template dispatch<Dispatcher>>(name, napi_default_method);
    }

    // Field is a pointer to a public data member.
    template <auto Field>
    static Descriptor field(const char* name) {
        return Base::template InstanceAccessor<&Class::template get<Field>, &Class::template set<Field>>(
            name, static_cast<napi_property_attributes>(napi_enumerable | napi_configurable));
    }

    static bool is_instance(const Napi::Value& value) {
        return value.IsObject() && value.As<Napi::Object>().CheckTypeTag(&TypeTag<T>::value);
    }

    // Call only after is_instance.
    static const std::shared_ptr<T>& get_shared(const Napi::Value& value) {
        return Base::Unwrap(value.As<Napi::Object>())->value_;
    }

private:
    template <auto Method>
    Napi::Value invoke(const Napi::CallbackInfo& info) {
        return Member<Method>::invoke(info, self(info));
    }

    template <auto Method>
    Napi::Value invoke_chained(const Napi::CallbackInfo& info) {
        Member<Method>::invoke(info, self(info));
        return info.This();
    }

    template <auto Dispatcher>
    Napi::Value dispatch(const Napi::CallbackInfo& info) {
        return translate_exceptions(info.Env(), [&] { return Dispatcher(info, self(info)); });
    }

    template <auto Field>
    Napi::Value get(const Napi::CallbackInfo& info) {
        T& object = self(info);
        return Convert<std::decay_t<decltype(object.*Field)>>::to_js(info.Env(), object.*Field);
    }

    template <auto Field>
    void set(const Napi::CallbackInfo& info, const Napi::Value& value) {
        T& object = self(info);
        object.*Field = Convert<std::decay_t<decltype(object.*Field)>>::from_js(value);
    }

    // Accessors can be extracted and applied to an unrelated object.
    static T& self(const Napi::CallbackInfo& info) {
        if (!is_instance(info.This())) throw Napi::TypeError::New(info.Env(), "Illegal invocation");
        return *get_shared(info.This());
    }

    std::shared_ptr<T> value_;
};

template <class R, class C, class... A, R (C::*Method)(A...)>
struct Member<Method> {
    static Napi::Value invoke(const Napi::CallbackInfo& info, C& self) {
        return call<R, A...>(info, [&](auto&... args) -> R { return (self.*Method)(args...); },
                             std::index_sequence_for<A...>{});
    }
};

template <class R, class C, class... A, R (C::*Method)(A...) const>
struct Member<Method> {
    static Napi::Value invoke(const Napi::CallbackInfo& info, const C& self) {
        return call<R, A...>(info, [&](auto&... args) -> R { return (self.*Method)(args...); },
                             std::index_sequence_for<A...>{});
    }
};

template <class R, class C, class... A, R (*Function)(C&, A...)>
struct Member<Function> {
    static Napi::Value invoke(const Napi::CallbackInfo& info, C& self) {
        return call<R, A...>(info, [&](auto&... args) -> R { return Function(self, args...); },
                             std::index_sequence_for<A...>{});
    }
};

}  // namespace libminimal_node
