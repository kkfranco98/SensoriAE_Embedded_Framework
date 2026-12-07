#pragma once

#include <Arduino.h>

// Hashing a compile-time per stabilità
constexpr uint32_t fnv1a_hash(const char *str, uint32_t hash = 2166136261U)
{
    return (*str ? fnv1a_hash(str + 1, (hash ^ *str) * 16777619U) : hash);
}
