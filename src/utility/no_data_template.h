#pragma once

#include <cstring>
#include <limits>
#include <type_traits>

template <typename T>
T NO_DATA()
{
    T value;
    std::memset(&value, 0xFF, sizeof(T)); // Riempie tutti i byte con 0xFF
    return value;
}

template <>
constexpr int8_t NO_DATA() { return std::numeric_limits<int8_t>::min(); }

template <>
constexpr int16_t NO_DATA() { return std::numeric_limits<int16_t>::min(); }

template <>
constexpr int32_t NO_DATA() { return std::numeric_limits<int32_t>::min(); }

template <>
constexpr int64_t NO_DATA() { return std::numeric_limits<int64_t>::min(); }
