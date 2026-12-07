#pragma once

#include "interface.hpp"

#include <type_traits>

namespace SensoriAE::Samples
{
    template <typename T, Measurement_Unit MU, size_t N>
    class N_Axis_Sample : public Dev_stuff::Interface_N_Axis_Sample
    {
    private:
        SensoriAE::N_Axis_Value<T, N> _value;

    public:
        using value_type = T;
        static constexpr Measurement_Unit _measurement_unit = MU;
        static constexpr size_t axes = N;

        // -----------------------------
        // Ctors
        // -----------------------------
        N_Axis_Sample()
            : Dev_stuff::Interface_N_Axis_Sample(0, 0x00),
              _value()
        {
        }

        // ======= N == 1: costruttore scalare comodo (value, time, id) =======
        explicit N_Axis_Sample(T scalar,
                               uint64_t time_since_boot_in_micros = 0,
                               byte id = 0x00)
            : Dev_stuff::Interface_N_Axis_Sample(time_since_boot_in_micros, id),
              _value()
        {
            static_assert(N == 1, "Scalar constructor only valid for N == 1");
            _value[0] = scalar;
        }

        // ======= N > 1: richiede per forza N_Axis_Value<T,N> =======
        explicit N_Axis_Sample(const SensoriAE::N_Axis_Value<T, N> &v,
                               uint64_t time_since_boot_in_micros = 0,
                               byte id = 0x00)
            : Dev_stuff::Interface_N_Axis_Sample(time_since_boot_in_micros, id),
              _value(v)
        {
            // // static_assert(N > 1, "Use the scalar constructor for N == 1"); // non serve //TODO da togliere
        }

        N_Axis_Sample(const N_Axis_Sample &other)
            : Dev_stuff::Interface_N_Axis_Sample(other),
              _value(other._value)
        {
        }

        // conversione tra T diversi, stessa MU e stesso N
        template <typename U>
        explicit N_Axis_Sample(const N_Axis_Sample<U, MU, N> &other)
            : Dev_stuff::Interface_N_Axis_Sample(other.get_time_since_boot_in_microseconds(),
                                                 other.get_sample_id()),
              _value()
        {
            const auto &ov = other.get_value();
            for (size_t i = 0; i < N; ++i)
                _value[i] = static_cast<T>(ov[i]);
        }

        // impedire conversioni con unità diverse o N diverso
        template <typename U, Measurement_Unit OTHER_MU, size_t OTHER_N>
        N_Axis_Sample(const N_Axis_Sample<U, OTHER_MU, OTHER_N> &) = delete;

        virtual void set_to_invalid() override { this->set_sample(N_Axis_Value<T, N>(), 0, 0x00); }

    private:
        static N_Axis_Sample _make_no_data(std::true_type /*N==1*/) { return N_Axis_Sample(NO_DATA<T>(), 0, 0x00); }
        static N_Axis_Sample _make_no_data(std::false_type /*N!=1*/) { return N_Axis_Sample(SensoriAE::N_Axis_Value<T, N>(), 0, 0x00); }

        static bool _is_no_data_value(const SensoriAE::N_Axis_Value<T, N> &v)
        {
            // conservativo: NO_DATA se almeno un asse è NO_DATA
            for (size_t i = 0; i < N; ++i)
                if (v[i] == NO_DATA<T>())
                    return true;
            return false;
        }

    public:
        size_t how_many_axes() const override { return N; }

        Helper::Sample_Type get_sample_type() const override
        {
            return Helper::sample_type_of<T>::value;
        }

        const void *get_raw_values() const override { return _value.array.data(); }

        size_t get_raw_values_size() const override { return _value.array.size() * sizeof(T); }

        static const N_Axis_Sample &NO_DATA_SAMPLE()
        {
            static const N_Axis_Sample temp =
                _make_no_data(std::integral_constant<bool, (N == 1)>{});
            return temp;
        }

        const T &axis(size_t i) const { return _value.at(i); }

        // solo N==1: accesso scalare
        T get_scalar()
        {
            static_assert(N == 1, "get_scalar() only valid for N == 1");
            return _value[0];
        }

        const T &get_scalar() const
        {
            static_assert(N == 1, "scalar_ref() only valid for N == 1");
            return _value[0];
        }

        // -----------------------------
        // Overrides Abstract_Sample
        // -----------------------------
        bool is_valid() const override
        {
            return !(_is_no_data_value(_value) ||
                     _measurement_unit == Measurement_Unit::error_INVALID ||
                     this->_time_since_boot_in_microseconds == 0);
        }

        Measurement_Unit get_measurement_unit() const override { return _measurement_unit; }
        Dev_stuff::Abstract_Sample *clone() const override { return new N_Axis_Sample(*this); }

        String to_string() const override
        {
            String s;

            if (N == 1)
            {
                Helper::print_value_compact(s, _value[0]);
            }
            else
            {
                s += "[";
                for (size_t i = 0; i < N; ++i)
                {
                    Helper::print_value_compact(s, _value[i]);
                    if (i + 1 < N)
                        s += ", ";
                }
                s += "]";
            }

            s += " unit: ";
            s += Utility::measurement_unit_to_string(_measurement_unit);

            s += " time: ";
            s += Utility::to_string(this->_time_since_boot_in_microseconds);

            s += " byte: ";
            s += String(this->_sample_id);

            s += " (HEX: ";
            s += String(this->_sample_id, HEX);
            s += ")";

            return s;
        }

        uint32_t get_type_id() const override { return type_id(); }
        static constexpr uint32_t type_id()
        {
            return fnv1a_hash(__PRETTY_FUNCTION__);
        }

        // -----------------------------
        // Accessors
        // -----------------------------
        const SensoriAE::N_Axis_Value<T, N> &get_value() const { return _value; }
        SensoriAE::N_Axis_Value<T, N> &get_value() { return _value; }

        // Accesso all’asse con controllo dell’indice
        const T &at(size_t i) const { return _value.at(i); }
        T &at(size_t i) { return _value.at(i); }

        // Setter coerente
        void set_sample(const SensoriAE::N_Axis_Value<T, N> &v,
                        uint64_t time_since_boot_in_micros,
                        byte id)
        {
            _value = v;
            this->_time_since_boot_in_microseconds = time_since_boot_in_micros;
            this->_sample_id = id;
        }

        void set_sample(T scalar,
                        uint64_t time_since_boot_in_micros,
                        byte id)
        {
            static_assert(N == 1, "set_sample(scalar) only valid for N == 1");
            _value[0] = scalar;
            this->_time_since_boot_in_microseconds = time_since_boot_in_micros;
            this->_sample_id = id;
        }
    };

    template <typename T, Measurement_Unit MU>
    using Scalar_Sample = N_Axis_Sample<T, MU, 1>;

    template <typename T, Measurement_Unit MU>
    using _3_Axis_Sample = N_Axis_Sample<T, MU, 3>;

    using Quaternion_Sample = N_Axis_Sample<double, Measurement_Unit::none_DIMENSIONLESS, 4>; // TODO da ricontrollare

}
