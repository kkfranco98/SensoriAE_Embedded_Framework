#pragma once

#if defined(ESP32)

#include <Arduino.h>
#include <FS.h>

#include "../backend/FS_backend_interface/FS_backend_interface.hpp"
#include "../layout/layout_interface/layout_interface.hpp"

#include "sample/include.h"
#include "exporter/exporter_interface/exporter_interface.hpp"

namespace SensoriAE::Storage
{
    class Sample_Packet_Saver
    {
    public:
        Sample_Packet_Saver(Backend::FS_Backend_Interface &fs_backend,
                            Layout::Layout_Interface &main_layout,
                            Dev_stuff::Exporter_Interface &main_exporter,
                            Layout::Layout_Interface &collision_layout,
                            Dev_stuff::Exporter_Interface &collision_exporter);

        bool begin();

        /// Forward del tick del backend (comodo da chiamare nel loop/task)
        void tick() { _fs.tick(); }

        bool is_ready() const { return _fs.is_ready(); }

        bool has_data() const;

        bool save(const Samples::Sample_Packet &packet);

        // Opens the next queued file for reading without removing it.
        // The caller must close the file.
        bool open_next(File &out_file,
                       char *out_path = nullptr,
                       size_t out_path_len = 0);

        bool copy_next_to(Print &dst,
                          size_t &out_len,
                          char *out_path = nullptr,
                          size_t out_path_len = 0);

        bool pop_next();

        bool last_save_was_collision() const { return _last_save_collision; }
        uint32_t collision_save_count() const { return _collision_save_count; }

        bool maintenance_step_main(uint16_t max_ops = 1)
        {
            return _main_layout.maintenance_step(max_ops);
        }

    private:
        Backend::FS_Backend_Interface &_fs;

        Layout::Layout_Interface &_main_layout;
        Dev_stuff::Exporter_Interface &_main_exporter;

        Layout::Layout_Interface &_collision_layout;
        Dev_stuff::Exporter_Interface &_collision_exporter;

        static const size_t MAX_PATH = 128;
        char _last_opened_next_path[MAX_PATH];
        bool _last_next_valid;

        bool _last_save_collision;
        uint32_t _collision_save_count;

        static bool safe_copy(char *dst, size_t dst_len, const char *src);

        bool write_one(Layout::Layout_Interface &layout,
                       Dev_stuff::Exporter_Interface &exporter,
                       const Samples::Sample_Packet &packet,
                       bool check_final_exists);
    };
}

#endif