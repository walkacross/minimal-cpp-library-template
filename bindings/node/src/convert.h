#pragma once

// Conversions between JavaScript and C++ values, and the translation of C++
// exceptions. pybind11 ships the equivalent of this file; node-addon-api does
// not, so this is the part to copy when starting a new addon.

#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include <napi.h>

namespace libminimal_node {

// Runs f and rethrows C++ exceptions as JavaScript errors. Every call into the
// core goes through here: an exception must never cross the C boundary of Node-API.
template <class F>
auto translate_exceptions(Napi::Env env, F&& f) -> decltype(f()) {
    try {
        return f();
    } catch (const Napi::Error&) {
        throw;  // already a JavaScript error
    } catch (const std::out_of_range& e) {
        throw Napi::RangeError::New(env, e.what());
    } catch (const std::exception& e) {
        throw Napi::Error::New(env, e.what());
    }
}

// Convert<T>::from_js throws a TypeError if the value does not have the
// expected type. There is no implicit conversion: "1" is not a number.
template <class T, class Enable = void>
struct Convert;

[[noreturn]] inline void throw_expected(const Napi::Value& value, const std::string& expected) {
    throw Napi::TypeError::New(value.Env(), "expected " + expected);
}

template <>
struct Convert<bool> {
    static Napi::Value to_js(Napi::Env env, bool value) { return Napi::Boolean::New(env, value); }
};

template <>
struct Convert<double> {
    static double from_js(const Napi::Value& value) {
        if (!value.IsNumber()) throw_expected(value, "a number");
        return value.As<Napi::Number>().DoubleValue();
    }
    static Napi::Value to_js(Napi::Env env, double value) { return Napi::Number::New(env, value); }
};

template <>
struct Convert<int> {
    static int from_js(const Napi::Value& value) {
        const double number = value.IsNumber() ? value.As<Napi::Number>().DoubleValue() : std::nan("");
        // the negated form also rejects NaN
        if (!(number >= std::numeric_limits<int>::min() && number <= std::numeric_limits<int>::max()) ||
            number != std::trunc(number)) {
            throw_expected(value, "a 32-bit integer");
        }
        return static_cast<int>(number);
    }
    static Napi::Value to_js(Napi::Env env, int value) { return Napi::Number::New(env, value); }
};

template <>
struct Convert<std::string> {
    static std::string from_js(const Napi::Value& value) {
        if (!value.IsString()) throw_expected(value, "a string");
        return value.As<Napi::String>().Utf8Value();
    }
    static Napi::Value to_js(Napi::Env env, const std::string& value) { return Napi::String::New(env, value); }
};

template <class T>
struct Convert<std::vector<T>> {
    static std::vector<T> from_js(const Napi::Value& value) {
        if constexpr (std::is_same_v<T, double>) {
            if (value.IsTypedArray() && value.As<Napi::TypedArray>().TypedArrayType() == napi_float64_array) {
                const auto array = value.As<Napi::Float64Array>();
                return std::vector<double>(array.Data(), array.Data() + array.ElementLength());
            }
        }
        if (!value.IsArray()) throw_expected(value, "an array");
        const auto array = value.As<Napi::Array>();
        std::vector<T> result;
        result.reserve(array.Length());
        for (uint32_t i = 0; i < array.Length(); ++i) {
            Napi::HandleScope scope(value.Env());
            result.push_back(Convert<T>::from_js(array.Get(i)));
        }
        return result;
    }
    static Napi::Value to_js(Napi::Env env, const std::vector<T>& value) {
        auto array = Napi::Array::New(env, value.size());
        for (std::size_t i = 0; i < value.size(); ++i) {
            array.Set(static_cast<uint32_t>(i), Convert<T>::to_js(env, value[i]));
        }
        return array;
    }
};

template <class... T>
struct Convert<std::tuple<T...>> {
    static Napi::Value to_js(Napi::Env env, const std::tuple<T...>& value) {
        auto array = Napi::Array::New(env, sizeof...(T));
        uint32_t i = 0;
        std::apply([&](const T&... item) { (array.Set(i++, Convert<T>::to_js(env, item)), ...); }, value);
        return array;
    }
};

template <class T>
struct Convert<std::map<std::string, T>> {
    static Napi::Value to_js(Napi::Env env, const std::map<std::string, T>& value) {
        auto object = Napi::Object::New(env);
        for (const auto& item : value) {
            Napi::HandleScope scope(env);
            object.Set(item.first, Convert<T>::to_js(env, item.second));
        }
        return object;
    }
};

}  // namespace libminimal_node
