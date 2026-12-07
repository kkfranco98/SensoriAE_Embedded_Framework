#pragma once

#include <Arduino.h>

#include "exporter/exporter_interface/exporter_interface.hpp"

#include "sample/include.h"

#include "utility/utility.h"

namespace SensoriAE::Exporter
{
    struct Json_Export_Options
    {
        // -------------------------
        // Output style
        // -------------------------
        bool jsonl_records = false;       // true: JSONL (epoch record + sample record per riga)
        bool endline_after_sample = true; // NEW: aggiunge '\n' dopo ogni sample JSON object

        // -------------------------
        // Packet epoch
        // -------------------------
        bool emit_packet_epoch = true;

        enum class Epoch_Mode
        {
            Always_Number,
            Nan_If_Zero,
            Always_Nan
        } epoch_mode = Epoch_Mode::Always_Number;

        enum class Epoch_Unit
        {
            us,
            ms,
            s
        } epoch_unit = Epoch_Unit::us;

        // -------------------------
        // Sample fields
        // -------------------------
        bool include_unit = true;
        bool include_time = true; // time_us (boot time)
        bool include_id = true;
        bool include_type = true;

        // JSONL only
        bool jsonl_include_kind = true;
    };

    class Json_Exporter : public Dev_stuff::Exporter_Interface
    {
    public:
        Json_Export_Options opt;

        const char *file_extension() const override { return "jsonl"; }

        //? per evitare hiding con la classe padre
        using Dev_stuff::Exporter_Interface::export_sample;
        using Dev_stuff::Exporter_Interface::export_sample_packet;

        // =========================
        // VISIT: N-axis sample
        // =========================
        void export_sample(const Dev_stuff::Interface_N_Axis_Sample &s, Print &out) override
        {
            _export_n_axis_sample_object(s, out, opt);

            if (opt.endline_after_sample)
                out.print("\n");
        }

        // =========================
        // VISIT: sample packet
        // =========================
        void export_sample_packet(const Samples::Sample_Packet &packet, Print &out) override
        {
            const int64_t epoch_us = packet.get_epoch_in_micros();

            // ---------- JSONL ----------
            if (opt.jsonl_records)
            {
                if (opt.emit_packet_epoch)
                {
                    out.print("{");
                    if (opt.jsonl_include_kind)
                        out.print("\"kind\":\"packet_epoch\",");
                    out.print("\"epoch_unit\":\"");
                    _print_epoch_unit(out, opt.epoch_unit);
                    out.print("\",");
                    out.print("\"epoch\":");
                    _print_epoch_value(out, epoch_us, opt);
                    out.print("}\n");
                }

                // in JSONL i sample sono record per riga => lasciamo endline_after_sample = true
                for (const auto &up : packet.get_samples_vector())
                {
                    if (!up)
                        continue;
                    up->accept_exporter(*this, out); // visitor puro
                }
                return;
            }

            // ---------- Packet object (1 riga per packet) ----------
            out.print("{");

            if (opt.emit_packet_epoch)
            {
                out.print("\"epoch_unit\":\"");
                _print_epoch_unit(out, opt.epoch_unit);
                out.print("\",");
                out.print("\"epoch\":");
                _print_epoch_value(out, epoch_us, opt);
                out.print(",");
            }

            out.print("\"samples\":[");

            // Suppress newlines between samples without changing the exporter's settings.
            Json_Export_Options local = opt;
            local.endline_after_sample = false;

            const auto &vec = packet.get_samples_vector();
            for (size_t i = 0; i < vec.size(); ++i)
            {
                if (!vec[i])
                    continue;

                // virgola tra elementi: attenzione agli "holes"
                // soluzione semplice: gestisco un flag
            }

            bool first = true;
            for (const auto &up : vec)
            {
                if (!up)
                    continue;
                if (!first)
                    out.print(",");
                first = false;

                _export_sample_with_options(*up, out, local);
            }

            out.print("]}");
            out.print("\n");
        }

    private:
        // =========================
        // Helper: export sample with custom options (no stato, no RAII)
        // =========================
        void _export_sample_with_options(const Dev_stuff::Abstract_Sample &s, Print &out, const Json_Export_Options &o)
        {
            // Samples in packet mode must implement Interface_N_Axis_Sample.
            const auto &na = static_cast<const Dev_stuff::Interface_N_Axis_Sample &>(s);

            _export_n_axis_sample_object(na, out, o);
            if (o.endline_after_sample)
                out.print("\n");
        }

        // =========================
        // Core JSON object for N-axis sample
        // =========================
        static void _export_n_axis_sample_object(const Dev_stuff::Interface_N_Axis_Sample &s,
                                                 Print &out,
                                                 const Json_Export_Options &o)
        {
            out.print("{");

            if (o.jsonl_records && o.jsonl_include_kind)
            {
                out.print("\"kind\":\"sample\",");
            }

            out.print("\"value\":{");

            const size_t n = s.how_many_axes();
            const uint8_t *raw = static_cast<const uint8_t *>(s.get_raw_values());

            for (size_t i = 0; i < n; ++i)
            {
                if (i)
                    out.print(",");
                out.print("\"v");
                out.print((unsigned long)i);
                out.print("\":");
                _print_axis_value(out, s.get_sample_type(), raw, i);
            }

            out.print("}");

            if (o.include_unit)
            {
                out.print(",\"unit\":\"");
                out.print(Utility::measurement_unit_to_string(s.get_measurement_unit()));
                out.print("\"");
            }

            if (o.include_time)
            {
                out.print(",\"time_us\":");
                out.print((unsigned long long)s.get_time_since_boot_in_microseconds());
            }

            if (o.include_id)
            {
                out.print(",\"id\":");
                out.print((unsigned int)s.get_sample_id());
            }

            if (o.include_type)
            {
                out.print(",\"type\":\"");
                out.print(SensoriAE::Helper::sample_type_to_cstr(s.get_sample_type()));
                out.print("\"");
            }

            out.print("}");
        }

        // =========================
        // Epoch helpers (no duplicazione con file comuni perché sono specifici JSON exporter)
        // =========================
        static inline void _print_epoch_unit(Print &out, Json_Export_Options::Epoch_Unit u)
        {
            switch (u)
            {
            case Json_Export_Options::Epoch_Unit::us:
                out.print("us");
                break;
            case Json_Export_Options::Epoch_Unit::ms:
                out.print("ms");
                break;
            case Json_Export_Options::Epoch_Unit::s:
                out.print("s");
                break;
            }
        }

        static inline void _print_epoch_value(Print &out, int64_t epoch_us, const Json_Export_Options &o)
        {
            // JSON standard: niente NaN -> null
            switch (o.epoch_mode)
            {
            case Json_Export_Options::Epoch_Mode::Always_Nan:
                out.print("null");
                return;

            case Json_Export_Options::Epoch_Mode::Nan_If_Zero:
                if (epoch_us == 0)
                {
                    out.print("null");
                    return;
                }
                // fallthrough

            case Json_Export_Options::Epoch_Mode::Always_Number:
            default:
                switch (o.epoch_unit)
                {
                case Json_Export_Options::Epoch_Unit::us:
                    out.print((long long)epoch_us);
                    break;
                case Json_Export_Options::Epoch_Unit::ms:
                    out.print((long long)(epoch_us / 1000));
                    break;
                case Json_Export_Options::Epoch_Unit::s:
                    out.print((long long)(epoch_us / 1000000));
                    break;
                }
                return;
            }
        }

        // =========================
        // Print axis value using your common compact printer
        // =========================
        static inline void _print_axis_value(Print &out,
                                             SensoriAE::Helper::Sample_Type t,
                                             const uint8_t *raw,
                                             size_t axis_index)
        {
            using SensoriAE::Helper::Sample_Type;

            switch (t)
            {
            case Sample_Type::u8:
                SensoriAE::Helper::print_value_compact(out, ((const uint8_t *)raw)[axis_index]);
                return;
            case Sample_Type::u16:
                SensoriAE::Helper::print_value_compact(out, ((const uint16_t *)raw)[axis_index]);
                return;
            case Sample_Type::u32:
                SensoriAE::Helper::print_value_compact(out, ((const uint32_t *)raw)[axis_index]);
                return;
            case Sample_Type::u64:
                SensoriAE::Helper::print_value_compact(out, ((const uint64_t *)raw)[axis_index]);
                return;

            case Sample_Type::i8:
                SensoriAE::Helper::print_value_compact(out, ((const int8_t *)raw)[axis_index]);
                return;
            case Sample_Type::i16:
                SensoriAE::Helper::print_value_compact(out, ((const int16_t *)raw)[axis_index]);
                return;
            case Sample_Type::i32:
                SensoriAE::Helper::print_value_compact(out, ((const int32_t *)raw)[axis_index]);
                return;
            case Sample_Type::i64:
                SensoriAE::Helper::print_value_compact(out, ((const int64_t *)raw)[axis_index]);
                return;

            case Sample_Type::f32:
                SensoriAE::Helper::print_value_compact(out, ((const float *)raw)[axis_index]);
                return;
            case Sample_Type::f64:
                SensoriAE::Helper::print_value_compact(out, ((const double *)raw)[axis_index]);
                return;

            case Sample_Type::B:
                out.print(((const bool *)raw)[axis_index] ? "true" : "false");
                return;

            default:
                out.print("0");
                return;
            }
        }
    };
}
