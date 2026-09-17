#pragma once
#include <charconv>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
using namespace std::string_literals;

inline int64_t mana_add(int64_t left, int64_t right) {
  int64_t result;
  if (__builtin_add_overflow(left, right, &result))
    throw std::runtime_error("integer overflow");
  return result;
}
inline int64_t mana_sub(int64_t left, int64_t right) {
  int64_t result;
  if (__builtin_sub_overflow(left, right, &result))
    throw std::runtime_error("integer overflow");
  return result;
}
inline int64_t mana_mul(int64_t left, int64_t right) {
  int64_t result;
  if (__builtin_mul_overflow(left, right, &result))
    throw std::runtime_error("integer overflow");
  return result;
}
inline int64_t mana_div(int64_t left, int64_t right) {
  if (right == 0 ||
      (left == std::numeric_limits<int64_t>::min() && right == -1))
    throw std::runtime_error("invalid integer division");
  return left / right;
}
inline int64_t mana_rem(int64_t left, int64_t right) {
  if (right == 0)
    throw std::runtime_error("division by zero");
  if (right == -1)
    return 0;
  return left % right;
}
inline int64_t mana_neg(int64_t value) { return mana_sub(0, value); }
inline std::string mana_add(const std::string &left, const std::string &right) {
  return left + right;
}
inline int64_t mana_fn_text_len(const std::string &value) {
  return static_cast<int64_t>(value.size());
}
inline int64_t mana_fn_text_byte(const std::string &value, int64_t index) {
  return static_cast<unsigned char>(value.at(static_cast<size_t>(index)));
}
inline std::string mana_fn_text_slice(const std::string &value, int64_t start,
                                      int64_t end) {
  if (start < 0 || end < start || end > mana_fn_text_len(value))
    throw std::runtime_error("invalid text range");
  return value.substr(static_cast<size_t>(start),
                      static_cast<size_t>(end - start));
}
inline int64_t mana_fn_text_find(const std::string &value,
                                 const std::string &needle, int64_t start) {
  if (start < 0)
    throw std::runtime_error("negative text position");
  auto result = value.find(needle, static_cast<size_t>(start));
  return result == std::string::npos ? -1 : static_cast<int64_t>(result);
}
inline void mana_fn_text_append(std::string &value, const std::string &suffix) {
  value.append(suffix);
}
inline std::string mana_fn_text_char(int64_t value) {
  if (value < 0 || value > 255)
    throw std::runtime_error("byte out of range");
  return std::string(1, static_cast<char>(value));
}
inline int64_t mana_fn_text_int(const std::string &value) {
  int64_t result = 0;
  auto parsed =
      std::from_chars(value.data(), value.data() + value.size(), result);
  if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size())
    throw std::runtime_error("invalid integer");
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
      } else
        result += static_cast<char>(byte);
    }
  }
  return result + '"';
}
template <class T> int64_t mana_fn_list_len(const std::vector<T> &value) {
  return static_cast<int64_t>(value.size());
}
template <class T>
T mana_fn_list_get(const std::vector<T> &value, int64_t index) {
  return value.at(static_cast<size_t>(index));
}
template <class T>
void mana_fn_list_push(std::vector<T> &value, const T &item) {
  value.push_back(item);
}
template <class T>
void mana_fn_list_set(std::vector<T> &value, int64_t index, const T &item) {
  value.at(static_cast<size_t>(index)) = item;
}
template <class T> void mana_fn_list_pop(std::vector<T> &value) {
  if (value.empty())
    throw std::runtime_error("cannot pop empty list");
  value.pop_back();
}
inline void mana_fn_print(const std::string &value) {
  std::cout << value << '\n';
}
inline void mana_fn_print(int64_t value) { std::cout << value << '\n'; }
inline void mana_fn_print(bool value) {
  std::cout << (value ? "true" : "false") << '\n';
}

#include "system.hpp"
