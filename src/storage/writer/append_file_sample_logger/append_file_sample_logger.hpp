#pragma once

#if defined(ESP32)

#include <Arduino.h>
#include <FS.h>

#include "../sample_writer_interface/sample_writer_interface.hpp"
#include "../../backend/FS_backend_interface/FS_backend_interface.hpp"

#include "exporter/exporter_interface/exporter_interface.hpp"

namespace SensoriAE::Storage::Writer
{
    class Append_File_Sample_Logger : public Sample_Writer_Interface
    {
    public:
        struct Config
        {
            const char *path;
            bool append_newline_after_record;
            bool flush_each_save;
            bool create_parent_dirs;

            Config()
                : path("/samples.bin"),
                  append_newline_after_record(false),
                  flush_each_save(true),
                  create_parent_dirs(true)
            {
            }

            Config(const char *p,
                   bool newline,
                   bool flush,
                   bool create_dirs)
                : path(p ? p : "/samples.bin"),
                  append_newline_after_record(newline),
                  flush_each_save(flush),
                  create_parent_dirs(create_dirs)
            {
            }
        };

        Append_File_Sample_Logger(Backend::FS_Backend_Interface &fs_backend,
                                  Dev_stuff::Exporter_Interface &exporter,
                                  const Config &cfg);

        Append_File_Sample_Logger(Backend::FS_Backend_Interface &fs_backend,
                                  Dev_stuff::Exporter_Interface &exporter,
                                  const char *path);

        bool begin() override;

        bool print_file_to(Print &dst,
                   size_t max_bytes = 0,
                   bool print_header = true);

        void tick() override
        {
            _fs.tick();
        }

        bool is_ready() override
        {
            return _fs.is_ready();
        }

        bool save(const Samples::Sample_Packet &packet) override;

        const char *path() const
        {
            return _cfg.path;
        }

        uint32_t save_count() const
        {
            return _save_count;
        }

        uint32_t error_count() const
        {
            return _error_count;
        }

    private:
        Backend::FS_Backend_Interface &_fs;
        Dev_stuff::Exporter_Interface &_exporter;
        Config _cfg;

        uint32_t _save_count = 0;
        uint32_t _error_count = 0;

        static const size_t MAX_PATH = 128;

        bool valid_path() const;

        bool ensure_parent_dirs();
        bool ensure_dir_recursive(const char *dir_path);

        void on_io_error();
    };
}

#endif