#pragma once

#include "sample/abstract_sample/abstract_sample.hpp"

namespace SensoriAE::Samples
{
    class Sample_Packet
    {
    private:
        int64_t _epoch_in_micros;
        std::vector<std::unique_ptr<Dev_stuff::Abstract_Sample>> _samples;

    public:
        Sample_Packet() : _epoch_in_micros(-1) {}
        Sample_Packet(const int64_t &epoch_in_micros) : _epoch_in_micros(epoch_in_micros) {}

        Sample_Packet(const Sample_Packet &other)
        {
            SensoriAE_DBG(" $$ COPY SAMPLE PACKET");
            _samples.clear(); // TODO in teoria non necessario

            _epoch_in_micros = other._epoch_in_micros;

            for (const auto &sample_ptr : other._samples)
            {
                _samples.push_back(std::unique_ptr<Dev_stuff::Abstract_Sample>(sample_ptr->clone())); // Clona ogni elemento
            }
        }

        ~Sample_Packet()
        {
            SensoriAE_DBG(" $$ DELETE SAMPLE PACKET");
            _samples.clear(); // TODO in teoria non necessario
        }

        void add_sample(const Dev_stuff::Abstract_Sample &s)
        {
            _samples.push_back(std::unique_ptr<Dev_stuff::Abstract_Sample>(s.clone()));
        }

        const std::vector<std::unique_ptr<Dev_stuff::Abstract_Sample>> &get_samples_vector() const { return _samples; }

        void remove_sample_at(int index)
        {
            _samples.erase(_samples.begin() + index);
        }

        bool have_at_least_one_measurement_unit_of(Measurement_Unit measurement_unit)
        {
            bool result = false;
            for (const auto &sample_ptr : _samples)
            {
                if (sample_ptr->get_measurement_unit() == measurement_unit)
                {
                    result = true;
                    break;
                }
            }
            return result;
        }

        void delete_all_samples() { _samples.clear(); }

        Sample_Packet &operator=(const Sample_Packet &other) // TODO forse cambiare con reserve e emplace_back
        {
            if (this != &other)
            {
                _samples.clear();

                _epoch_in_micros = other._epoch_in_micros;

                for (const auto &sample_ptr : other._samples)
                {
                    _samples.push_back(std::unique_ptr<Dev_stuff::Abstract_Sample>(sample_ptr->clone()));
                }
            }
            return *this;
        }

        int64_t get_epoch_in_micros() const { return _epoch_in_micros; }

        void destroy_entire_sample_packet()
        {
            _samples.clear();
            _epoch_in_micros = 0;
        }

        String to_string()
        {
            String result = "\n[Epoch in micros]: " + Utility::to_string(_epoch_in_micros)  + "\n";

            for (size_t i = 0; i < _samples.size(); i++)
            {
                result += "AT[" + String(i) + "]: " + _samples.at(i).get()->to_string() + "\n";
            }
            return result;
        }
    };
}
