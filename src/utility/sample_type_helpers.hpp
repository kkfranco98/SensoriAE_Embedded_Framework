#pragma once

#include <Arduino.h>

namespace SensoriAE::Helper
{
    enum class Sample_Type
    {
        Unknown = -1,
        Raw = 0,
        u8 = 1,
        u16,
        u32,
        u64,
        i8,
        i16,
        i32,
        i64,
        f32,
        f64,
        B
    };

    inline const char *sample_type_to_cstr(Sample_Type t)
    {
        switch (t)
        {
        case Sample_Type::u8:
            return "u8";
        case Sample_Type::u16:
            return "u16";
        case Sample_Type::u32:
            return "u32";
        case Sample_Type::u64:
            return "u64";
        case Sample_Type::i8:
            return "i8";
        case Sample_Type::i16:
            return "i16";
        case Sample_Type::i32:
            return "i32";
        case Sample_Type::i64:
            return "i64";
        case Sample_Type::f32:
            return "f32";
        case Sample_Type::f64:
            return "f64";
        case Sample_Type::B:
            return "bool";
        case Sample_Type::Raw:
            return "raw";
        default:
            return "unknown";
        }
    }

    template <typename T>
    struct sample_type_of
    {
        static constexpr Sample_Type value =
            std::is_same<T, uint8_t>::value ? Sample_Type::u8 : std::is_same<T, uint16_t>::value ? Sample_Type::u16
                                                            : std::is_same<T, uint32_t>::value   ? Sample_Type::u32
                                                            : std::is_same<T, uint64_t>::value   ? Sample_Type::u64
                                                            : std::is_same<T, int8_t>::value     ? Sample_Type::i8
                                                            : std::is_same<T, int16_t>::value    ? Sample_Type::i16
                                                            : std::is_same<T, int32_t>::value    ? Sample_Type::i32
                                                            : std::is_same<T, int64_t>::value    ? Sample_Type::i64
                                                            : std::is_same<T, float>::value      ? Sample_Type::f32
                                                            : std::is_same<T, double>::value     ? Sample_Type::f64
                                                            : std::is_same<T, bool>::value       ? Sample_Type::B
                                                                                                 : Sample_Type::Unknown;
    };
}
