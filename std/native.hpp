#pragma once
#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
using namespace std::string_literals;

template <class T> T mana_add(T left, T right) {
    if constexpr (std::is_integral_v<T>) {
        T result;
        if (__builtin_add_overflow(left, right, &result)) {
            throw std::runtime_error("integer overflow");
        }
        return result;
    } else {
        return left + right;
    }
}

template <class T> T mana_sub(T left, T right) {
    if constexpr (std::is_integral_v<T>) {
        T result;
        if (__builtin_sub_overflow(left, right, &result)) {
            throw std::runtime_error("integer overflow");
        }
        return result;
    } else {
        return left - right;
    }
}

template <class T> T mana_mul(T left, T right) {
    if constexpr (std::is_integral_v<T>) {
        T result;
        if (__builtin_mul_overflow(left, right, &result)) {
            throw std::runtime_error("integer overflow");
        }
        return result;
    } else {
        return left * right;
    }
}

template <class T> T mana_div(T left, T right) {
    if constexpr (std::is_integral_v<T>) {
        if (right == 0) {
            throw std::runtime_error("division by zero");
        }
        if constexpr (std::is_signed_v<T>) {
            if (left == std::numeric_limits<T>::min() && right == -1) {
                throw std::runtime_error("integer overflow");
            }
        }
    }
    return left / right;
}

template <class T> T mana_rem(T left, T right) {
    if (right == 0) {
        throw std::runtime_error("division by zero");
    }
    if constexpr (std::is_signed_v<T>) {
        if (right == -1) {
            return 0;
        }
    }
    return left % right;
}

template <class T> T mana_neg(T value) {
    if constexpr (std::is_floating_point_v<T>) {
        return -value;
    } else {
        return mana_sub(T{0}, value);
    }
}

template <class T, class U> T mana_cast(U value) {
    if constexpr (std::is_integral_v<T> && std::is_integral_v<U>) {
        if (!std::in_range<T>(value)) {
            throw std::runtime_error("integer conversion is out of range");
        }
    } else if constexpr (std::is_integral_v<T>) {
        long double upper = std::ldexp(1.0L, std::numeric_limits<T>::digits);
        long double lower = std::is_signed_v<T> ? -upper : 0.0L;
        if (!std::isfinite(value) || value < lower || value >= upper) {
            throw std::runtime_error("integer conversion is out of range");
        }
    }
    if constexpr (std::is_floating_point_v<T>) {
        long double limit = std::numeric_limits<T>::max();
        if (std::isfinite(value) && (value < -limit || value > limit)) {
            throw std::runtime_error("floating conversion is out of range");
        }
    }
    return static_cast<T>(value);
}

inline bool mana_fn_text_float_valid(const std::string &value, int64_t bits) {
    if (value.empty() || (bits != 32 && bits != 64)) {
        return false;
    }
    char *end = nullptr;
    errno = 0;
    double parsed
        = bits == 32 ? std::strtof(value.c_str(), &end) : std::strtod(value.c_str(), &end);
    return end == value.c_str() + value.size() && std::isfinite(parsed)
        && (errno != ERANGE || parsed != 0);
}

inline std::string mana_add(const std::string &left, const std::string &right) {
    return left + right;
}

inline int64_t mana_fn_text_len(const std::string &value) {
    return static_cast<int64_t>(value.size());
}

inline int64_t mana_fn_text_byte(const std::string &value, int64_t index) {
    return static_cast<unsigned char>(value.at(static_cast<size_t>(index)));
}

inline std::string mana_fn_text_slice(const std::string &value, int64_t start, int64_t end) {
    if (start < 0 || end < start || end > mana_fn_text_len(value)) {
        throw std::runtime_error("invalid text range");
    }
    return value.substr(static_cast<size_t>(start), static_cast<size_t>(end - start));
}

inline int64_t
mana_fn_text_find(const std::string &value, const std::string &needle, int64_t start) {
    if (start < 0) {
        throw std::runtime_error("negative text position");
    }
    auto result = value.find(needle, static_cast<size_t>(start));
    return result == std::string::npos ? -1 : static_cast<int64_t>(result);
}

inline void mana_fn_text_append(std::string &value, const std::string &suffix) {
    value.append(suffix);
}

inline std::string mana_fn_text_char(int64_t value) {
    if (value < 0 || value > 255) {
        throw std::runtime_error("byte out of range");
    }
    return std::string(1, static_cast<char>(value));
}

inline int64_t mana_fn_text_int(const std::string &value) {
    int64_t result = 0;
    auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) {
        throw std::runtime_error("invalid integer");
    }
    return result;
}

inline std::string mana_fn_text_number(int64_t value) {
    return std::to_string(value);
}

inline std::string mana_fn_text_quote(const std::string &value) {
    std::string result = "\"";
    for (unsigned char byte : value) {
        switch (byte) {
        case '"':
            result += "\\\"";
            break;
        case '\\':
            result += "\\\\";
            break;
        case '\n':
            result += "\\n";
            break;
        case '\r':
            result += "\\r";
            break;
        case '\t':
            result += "\\t";
            break;
        default:
            if (byte < 32) {
                result += '\\';
                result += static_cast<char>('0' + (byte >> 6));
                result += static_cast<char>('0' + ((byte >> 3) & 7));
                result += static_cast<char>('0' + (byte & 7));
            } else {
                result += static_cast<char>(byte);
            }
        }
    }
    return result + '"';
}

template <class T> int64_t mana_fn_list_len(const std::vector<T> &value) {
    return static_cast<int64_t>(value.size());
}

template <class T> decltype(auto) mana_fn_list_get(const std::vector<T> &value, int64_t index) {
    return value.at(static_cast<size_t>(index));
}

template <class T> void mana_fn_list_push(std::vector<T> &value, T item) {
    value.push_back(std::move(item));
}

template <class T> void mana_fn_list_set(std::vector<T> &value, int64_t index, T item) {
    value.at(static_cast<size_t>(index)) = std::move(item);
}

template <class T> void mana_fn_list_pop(std::vector<T> &value) {
    if (value.empty()) {
        throw std::runtime_error("cannot pop empty list");
    }
    value.pop_back();
}

inline void mana_fn_print(const std::string &value) {
    std::cout << value << '\n';
}

template <class T>
    requires(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>)
void mana_fn_print(T value) {
    if constexpr (std::is_floating_point_v<T>) {
        std::cout << std::setprecision(std::numeric_limits<T>::max_digits10) << value << '\n';
    } else if constexpr (std::is_signed_v<T>) {
        std::cout << static_cast<int64_t>(value) << '\n';
    } else {
        std::cout << static_cast<uint64_t>(value) << '\n';
    }
}

inline void mana_fn_print(bool value) {
    std::cout << (value ? "true" : "false") << '\n';
}

#include "system.hpp"
