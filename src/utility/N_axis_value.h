#pragma once

#include <array>
#include <cstddef>

#include "DBG.h"

namespace SensoriAE
{
    // =====================================================
    // N_Axis_Value<T, N>  (caso generale N > 1)
    // =====================================================
    template <class T, std::size_t N>
    struct N_Axis_Value
    {
        std::array<T, N> array;

        // Default: tutti NO_DATA
        N_Axis_Value()
        {
            for (std::size_t i = 0; i < N; ++i)
                array[i] = NO_DATA<T>();
        }

        // Costruttore con ESATTAMENTE N valori: N_Axis_Value<float,3>(x,y,z)
        template <typename... Args>
        explicit N_Axis_Value(Args... args)
            : array{{static_cast<T>(args)...}} // C++11: doppie graffe
        {
            static_assert(sizeof...(Args) == N,
                          "N_Axis_Value: number of constructor arguments must match N");
        }

        // Unchecked (veloce)
        T &operator[](std::size_t i) { return array[i]; }
        const T &operator[](std::size_t i) const { return array[i]; }

        // Checked (safe): log + dummy
        T &at(std::size_t i)
        {
            if (i >= N)
            {
                SensoriAE_ERR("N_Axis_Value::at() index out of range");
                static T dummy = NO_DATA<T>();
                return dummy;
            }
            return array[i];
        }

        const T &at(std::size_t i) const
        {
            if (i >= N)
            {
                SensoriAE_ERR("N_Axis_Value::at() index out of range");
                static T dummy = NO_DATA<T>();
                return dummy;
            }
            return array[i];
        }

        static constexpr std::size_t size() { return N; }

        // Moltiplicazione per scalare
        N_Axis_Value operator*(const T &scalar) const
        {
            N_Axis_Value out;
            for (std::size_t i = 0; i < N; ++i)
                out.array[i] = array[i] * scalar;
            return out;
        }

        // operatore di moltiplicazione per scalare commutativo
        friend N_Axis_Value operator*(const T &scalar, const N_Axis_Value &v)
        {
            return v * scalar;
        }

        N_Axis_Value operator+(const N_Axis_Value &other) const
        {
            N_Axis_Value out;
            for (std::size_t i = 0; i < N; ++i)
                out.array[i] = array[i] + other.array[i];
            return out;
        }

        N_Axis_Value operator-(const N_Axis_Value &other) const
        {
            N_Axis_Value out;
            for (std::size_t i = 0; i < N; ++i)
                out.array[i] = array[i] - other.array[i];
            return out;
        }

        N_Axis_Value &operator+=(const N_Axis_Value &other)
        {
            for (std::size_t i = 0; i < N; ++i)
                array[i] += other.array[i];
            return *this;
        }

        N_Axis_Value &operator-=(const N_Axis_Value &other)
        {
            for (std::size_t i = 0; i < N; ++i)
                array[i] -= other.array[i];
            return *this;
        }
    };

    // =====================================================
    // Specializzazione N_Axis_Value<T, 1>  (si comporta come T)
    // =====================================================
    template <class T>
    struct N_Axis_Value<T, 1>
    {
        std::array<T, 1> array;

        N_Axis_Value() { array[0] = NO_DATA<T>(); }

        explicit N_Axis_Value(const T &v) { array[0] = v; }

        // anche qui supporto "N valori" (cioè 1 valore) per coerenza
        template <typename... Args>
        explicit N_Axis_Value(Args... args)
            : array{{static_cast<T>(args)...}}
        {
            static_assert(sizeof...(Args) == 1,
                          "N_Axis_Value<T,1>: number of constructor arguments must be 1");
        }

        // accesso
        T &operator[](std::size_t) { return array[0]; }
        const T &operator[](std::size_t) const { return array[0]; }

        // checked
        T &at(std::size_t i)
        {
            if (i != 0)
            {
                SensoriAE_ERR("N_Axis_Value<T,1>::at() index out of range");
                static T dummy = NO_DATA<T>();
                return dummy;
            }
            return array[0];
        }

        const T &at(std::size_t i) const
        {
            if (i != 0)
            {
                SensoriAE_ERR("N_Axis_Value<T,1>::at() index out of range");
                static T dummy = NO_DATA<T>();
                return dummy;
            }
            return array[0];
        }

        static constexpr std::size_t size() { return 1; }

        // getter esplicito
        T &scalar() { return array[0]; }
        const T &scalar() const { return array[0]; }

        // ✅ conversione implicita: N_Axis_Value<T,1> -> T
        operator T &() { return array[0]; }
        operator const T &() const { return array[0]; }

        N_Axis_Value operator*(const T &scalar) const
        {
            N_Axis_Value out;
            out.array[0] = array[0] * scalar;
            return out;
        }

        friend N_Axis_Value operator*(const T &scalar, const N_Axis_Value &v)
        {
            return v * scalar;
        }

        N_Axis_Value operator+(const N_Axis_Value &other) const
        {
            return N_Axis_Value(array[0] + other.array[0]);
        }

        N_Axis_Value operator-(const N_Axis_Value &other) const
        {
            return N_Axis_Value(array[0] - other.array[0]);
        }

        N_Axis_Value &operator+=(const N_Axis_Value &other)
        {
            array[0] += other.array[0];
            return *this;
        }

        N_Axis_Value &operator-=(const N_Axis_Value &other)
        {
            array[0] -= other.array[0];
            return *this;
        }
    };

    template <typename T>
    using _3_Axis_Value = N_Axis_Value<T, 3>;
}
