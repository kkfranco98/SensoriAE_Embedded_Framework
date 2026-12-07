#pragma once

#if defined(ESP32)

#include "bucket_dir_store.hpp"

#include "../sample_queue_interface/sample_queue_interface.hpp"
#include "../../../backend/FS_backend_interface/FS_backend_interface.hpp"

#include "exporter/exporter_interface/exporter_interface.hpp"
#include "sample/include.h"

#include <Arduino.h>
#include <FS.h>

namespace SensoriAE::Storage::Writer
{
    class Bucket_Dir_Sample_Queue : public Sample_Queue_Interface
    {
    public:
        struct Config
        {
            const char *root;
            uint16_t max_files_per_bucket;
            const char *collision_root;
            Dev_stuff::Exporter_Interface *collision_exporter;

            Config()
                : root("/spool"),
                  max_files_per_bucket(60),
                  collision_root(nullptr),
                  collision_exporter(nullptr)
            {
            }

            Config(const char *queue_root,
                   uint16_t files_per_bucket,
                   const char *queue_collision_root = nullptr,
                   Dev_stuff::Exporter_Interface *queue_collision_exporter = nullptr)
                : root(queue_root ? queue_root : "/spool"),
                  max_files_per_bucket(files_per_bucket),
                  collision_root(queue_collision_root),
                  collision_exporter(queue_collision_exporter)
            {
            }
        };

        Bucket_Dir_Sample_Queue(Backend::FS_Backend_Interface &fs_backend,
                                Dev_stuff::Exporter_Interface &exporter,
                                const Config &cfg = Config());

        bool begin() override;

        void tick() override
        {
            _fs.tick();
        }

        bool is_ready() override
        {
            return _fs.is_ready();
        }

        bool save(const Samples::Sample_Packet &packet) override;

        bool has_next() const override;

        bool has_data() const
        {
            return has_next();
        }

        bool open_next(File &out_file,
                       char *out_id = nullptr,
                       size_t out_id_len = 0);

        bool copy_next_to(Print &dst,
                          size_t &out_len,
                          char *out_id = nullptr,
                          size_t out_id_len = 0) override;

        bool pop_next() override;

        bool maintenance_step(uint16_t max_ops = 1) override;

        bool maintenance_step_main(uint16_t max_ops = 1);

        bool maintenance_step_collision(uint16_t max_ops = 1);

        bool last_save_was_collision() const
        {
            return _last_save_collision;
        }

        uint32_t collision_save_count() const
        {
            return _collision_save_count;
        }

        const char *root() const
        {
            return effective_root(_cfg);
        }

        const char *collision_root() const
        {
            return effective_collision_root(_cfg);
        }

    private:
        Backend::FS_Backend_Interface &_fs;
        Dev_stuff::Exporter_Interface &_exporter;
        Config _cfg;
        Detail::Bucket_Dir_Store _main_store;
        Detail::Bucket_Dir_Store _collision_store;

        static const size_t MAX_PATH = 128;
        static const char *DEFAULT_ROOT;
        static const char *DEFAULT_COLLISION_ROOT;

        char _last_opened_next_id[MAX_PATH];
        bool _last_next_valid;
        bool _last_save_collision;
        uint32_t _collision_save_count;

        static const char *effective_root(const Config &cfg);
        static const char *effective_collision_root(const Config &cfg);
        static uint16_t effective_max_files_per_bucket(const Config &cfg);
        static bool safe_copy(char *dst, size_t dst_len, const char *src);

        Dev_stuff::Exporter_Interface &collision_exporter();

        bool write_one(Detail::Bucket_Dir_Store &store,
                       Dev_stuff::Exporter_Interface &exporter,
                       const Samples::Sample_Packet &packet,
                       bool check_final_exists);
    };
}

#endif
