#pragma once

#include <Arduino.h>
#include <type_traits>
#include <string.h>

namespace SensoriAE::Helper
{
    // =========================
    // Print adapters
    // =========================
    //! =========================================================================
    class StringPrint : public Print
    {
    public:
        explicit StringPrint(String &s) : _s(s) {}

        size_t write(uint8_t c) override
        {
            _s += (char)c;
            return 1;
        }

        size_t write(const uint8_t *buffer, size_t size) override
        {
            for (size_t i = 0; i < size; ++i)
                _s += (char)buffer[i];
            return size;
        }

    private:
        String &_s;
    };

    //! =========================================================================
    class ByteBufferPrint : public Print
    {
    public:
        ByteBufferPrint(uint8_t *dst, size_t cap) : _dst(dst), _cap(cap) {}

        size_t write(uint8_t b) override
        {
            if (_len >= _cap)
            {
                _overflowed = true;
                return 0;
            }
            _dst[_len++] = b;
            return 1;
        }

        size_t write(const uint8_t *buffer, size_t size) override
        {
            if (_len + size > _cap)
            {
                _overflowed = true;
                return 0;
            }
            memcpy(_dst + _len, buffer, size);
            _len += size;
            return size;
        }

        size_t size() const { return _len; }
        bool overflowed() const { return _overflowed; }

    private:
        uint8_t *_dst;
        size_t _cap;
        size_t _len = 0;
        bool _overflowed = false;
    };

    // =========================
    // Formatting helpers
    // =========================
    //! =========================================================================
    inline void print_hex_byte(Print &out, uint8_t b)
    {
        if (b < 0x10)
            out.print('0');
        out.print(b, HEX);
    }

    //! =========================================================================
inline void trim_float_string(char *buf)
    {
        if (!buf || !*buf)
            return;

        // trim leading spaces
        char *start = buf;
        while (*start == ' ')
            ++start;

        if (start != buf)
            memmove(buf, start, strlen(start) + 1);

        size_t len = strlen(buf);
        if (len == 0)
            return;

        // trim trailing zeros
        char *p = buf + len - 1;
        while (p > buf && *p == '0')
        {
            *p = '\0';
            --p;
        }

        // remove trailing '.' if present
        if (p > buf && *p == '.')
            *p = '\0';

        // evita "-0"
        if (strcmp(buf, "-0") == 0)
            strcpy(buf, "0");
    }

    // =========================================================================
    // floating point
    template <typename T>
    inline typename std::enable_if<std::is_floating_point<T>::value, void>::type
    print_value_compact(Print &out, T v)
    {
        char buf[48];

        // Format with six decimal places, then trim trailing zeros.
        snprintf(buf, sizeof(buf), "%.6f", (double)v);

        trim_float_string(buf);
        out.print(buf);
    }

    // =========================================================================
    // signed integral
    template <typename T>
    inline typename std::enable_if<
        std::is_integral<T>::value && std::is_signed<T>::value,
        void>::type
    print_value_compact(Print &out, T v)
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "%" PRId64, (int64_t)v);
        out.print(buf);
    }

    // =========================================================================
    // unsigned integral
    template <typename T>
    inline typename std::enable_if<
        std::is_integral<T>::value && !std::is_signed<T>::value,
        void>::type
    print_value_compact(Print &out, T v)
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "%" PRIu64, (uint64_t)v);
        out.print(buf);
    }

    // =========================================================================
    template <typename T>
    inline void print_number_compact(Print &out, T v)
    {
        print_value_compact(out, v);
    }

    // =========================================================================
    template <typename T>
    inline void print_value_compact(String &s, const T &v)
    {
        StringPrint sp(s);
        print_value_compact(sp, v);
    }

    // =========================================================================
    template <typename T>
    inline void print_number_compact(String &s, const T &v)
    {
        StringPrint sp(s);
        print_number_compact(sp, v);
    }

}
