#pragma once

#include <Arduino.h>

#include "utility/utility.h"

namespace SensoriAE::Samples
{
    class Sample_Packet;
}

namespace SensoriAE::Dev_stuff
{
    class Interface_N_Axis_Sample;

    class Exporter_Interface
    {
    public:
        virtual const char *file_extension() const = 0;

        //! this is the visit method for N_Axis_Sample
        virtual void export_sample(const Interface_N_Axis_Sample &sample, Print &out) = 0;
        void export_sample(const Interface_N_Axis_Sample &sample, String &out)
        {
            SensoriAE::Helper::StringPrint sp(out);
            export_sample(sample, sp);
        }

        // TODO altri export sample con altre classi figlie di abstract sample

        //! this is the visit method for sample packet
        virtual void export_sample_packet(const Samples::Sample_Packet &packet, Print &out) = 0;
        void export_sample_packet(const Samples::Sample_Packet &packet, String &out)
        {
            SensoriAE::Helper::StringPrint sp(out);
            export_sample_packet(packet, sp); // chiama il virtual Print&
        }
    };

}