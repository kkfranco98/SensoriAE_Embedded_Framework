#pragma once

#include "sensor/block/abstract_block/abstract_block.h"

namespace SensoriAE::Block
{

#define TEMPLATE_INSTANTIATION_MACRO_FOR_UNIT_CONVERTER_BLOCK \
    template <class INPUT_SAMPLE_TYPE, class OUTPUT_SAMPLE_TYPE, byte OUTPUT_BYTE_ID>

#define TEMPLATE_ARGUMENTS_MACRO_FOR_UNIT_CONVERTER_BLOCK \
    INPUT_SAMPLE_TYPE, OUTPUT_SAMPLE_TYPE, OUTPUT_BYTE_ID

    TEMPLATE_INSTANTIATION_MACRO_FOR_UNIT_CONVERTER_BLOCK
    class Unit_Converter_Block : public Dev_stuff::Abstract_Block
    {
    private:
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> _output_channel;

        bool update(const Dev_stuff::Abstract_Sample &temp_sample) override
        {
            if (temp_sample.get_type_id() != INPUT_SAMPLE_TYPE::type_id())
            {
                SensoriAE_ERR("UNIT CONVERTER -> type_id NOT COMPATIBLE!");
                return false;
            }

            // non mi serve una copia
            const auto &in = SENSORIAE_SAMPLE_AS(INPUT_SAMPLE_TYPE, temp_sample);

            // conversione determinata dai tipi (compile-time)
            const auto out = _convert_sample<INPUT_SAMPLE_TYPE::_measurement_unit,
                                             OUTPUT_SAMPLE_TYPE::_measurement_unit>(in);

            _output_channel.publish(out);
            return true;
        }

        void reset() override {};                 // non ha stati o oggetti da resettare anche se in teoria si può resettare last_update_in_microseconds
        bool is_ready() override { return true; } // essendo un downcaster è sempre ready (non ha qualcosa da caricare come un filtro)

    public:
        Subject::Single_Channel_Subject<OUTPUT_SAMPLE_TYPE> &get_output_channel() { return _output_channel; }

        static constexpr uint32_t input_type_id() { return INPUT_SAMPLE_TYPE::type_id(); }
        static constexpr uint32_t output_type_id() { return OUTPUT_SAMPLE_TYPE::type_id(); }

    private:
        // -------- conversione sample: usa SOLO scale/offset della tabella --------
        template <Measurement_Unit IN_MU, Measurement_Unit OUT_MU>
        static OUTPUT_SAMPLE_TYPE _convert_sample(const INPUT_SAMPLE_TYPE &in)
        {
            // 🧩 Coerenza tra Measurement_Unit e tipo di input
            static_assert(INPUT_SAMPLE_TYPE::_measurement_unit == IN_MU,
                          "\n[❌ UNIT CONVERTER] INPUT_SAMPLE_TYPE measurement unit does not match IN_MU");

            // 🧩 Coerenza tra Measurement_Unit e tipo di output
            static_assert(OUTPUT_SAMPLE_TYPE::_measurement_unit == OUT_MU,
                          "\n[❌ UNIT CONVERTER] OUTPUT_SAMPLE_TYPE measurement unit does not match OUT_MU");

            // 📐 Stesso numero di assi richiesto
            static_assert(INPUT_SAMPLE_TYPE::axes == OUTPUT_SAMPLE_TYPE::axes,
                          "\n[❌ 📐 UNIT CONVERTER] Axis mismatch: input and output must have the same number of axes");

            // 🔁 Conversione definita nella unit_converter_table
            static_assert(Dev_stuff::unit_convert<IN_MU, OUT_MU>::available,
                          "\n[❌ 🔁 UNIT CONVERTER] Conversion NOT AVAILABLE: add entry to unit_converter_table");

            // validità sample
            if (!in.is_valid())
                return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();

            using IN_T = typename INPUT_SAMPLE_TYPE::value_type;
            using OUT_T = typename OUTPUT_SAMPLE_TYPE::value_type;
            static constexpr size_t N = INPUT_SAMPLE_TYPE::axes;

            const auto &in_val = in.get_value();

            // se contiene NO_DATA, propaghiamo no-data
            if (_has_no_data<IN_T, N>(in_val))
                return OUTPUT_SAMPLE_TYPE::NO_DATA_SAMPLE();

            // scale + offset (offset può essere 0 per quasi tutte le unità)
            const OUT_T scale = (OUT_T)Dev_stuff::unit_convert<IN_MU, OUT_MU>::scale;
            const OUT_T offset = (OUT_T)Dev_stuff::unit_convert<IN_MU, OUT_MU>::offset;

            SensoriAE::N_Axis_Value<OUT_T, N> out_val;

            // conversione per asse: cast + scale + offset
            for (size_t i = 0; i < N; ++i)
                out_val[i] = (OUT_T)in_val[i] * scale + offset;

            // costruzione output: N_Axis_Sample gestisce N==1 internamente via specializzazione N_Axis_Value<T,1>
            return OUTPUT_SAMPLE_TYPE(out_val,
                                      in.get_time_since_boot_in_microseconds(),
                                      OUTPUT_BYTE_ID);
        }

        // -------- helper: check NO_DATA per asse (coerente con is_valid conservativo) --------
        template <typename T, size_t N>
        static bool _has_no_data(const SensoriAE::N_Axis_Value<T, N> &v)
        {
            for (size_t i = 0; i < N; ++i)
                if (v[i] == NO_DATA<T>())
                    return true;
            return false;
        }
    };

#undef TEMPLATE_INSTANTIATION_MACRO_FOR_UNIT_CONVERTER_BLOCK
#undef TEMPLATE_ARGUMENTS_MACRO_FOR_UNIT_CONVERTER_BLOCK
}
