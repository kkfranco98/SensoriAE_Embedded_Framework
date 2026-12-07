#if defined(ESP32)

#include "bucket_dir_sample_queue.hpp"

#include <string.h>

namespace SensoriAE::Storage::Writer
{
    const char *Bucket_Dir_Sample_Queue::DEFAULT_ROOT = "/spool";
    const char *Bucket_Dir_Sample_Queue::DEFAULT_COLLISION_ROOT = "/spool_collision";

    Bucket_Dir_Sample_Queue::Bucket_Dir_Sample_Queue(
        Backend::FS_Backend_Interface &fs_backend,
        Dev_stuff::Exporter_Interface &exporter,
        const Config &cfg)
        : _fs(fs_backend),
          _exporter(exporter),
          _cfg(cfg),
          _main_store(effective_root(_cfg), effective_max_files_per_bucket(_cfg)),
          _collision_store(effective_collision_root(_cfg), effective_max_files_per_bucket(_cfg)),
          _last_next_valid(false),
          _last_save_collision(false),
          _collision_save_count(0)
    {
        _last_opened_next_id[0] = '\0';
    }

    const char *Bucket_Dir_Sample_Queue::effective_root(const Config &cfg)
    {
        return (cfg.root && cfg.root[0]) ? cfg.root : DEFAULT_ROOT;
    }

    const char *Bucket_Dir_Sample_Queue::effective_collision_root(const Config &cfg)
    {
        return (cfg.collision_root && cfg.collision_root[0]) ? cfg.collision_root : DEFAULT_COLLISION_ROOT;
    }

    uint16_t Bucket_Dir_Sample_Queue::effective_max_files_per_bucket(const Config &cfg)
    {
        return cfg.max_files_per_bucket > 0 ? cfg.max_files_per_bucket : 60;
    }

    bool Bucket_Dir_Sample_Queue::begin()
    {
        if (!_fs.begin())
            return false;

        if (!_main_store.begin(_fs))
            return false;

        if (!_collision_store.begin(_fs))
            return false;

        _last_next_valid = false;
        _last_opened_next_id[0] = '\0';
        _last_save_collision = false;
        _collision_save_count = 0;

        return true;
    }

    bool Bucket_Dir_Sample_Queue::has_next() const
    {
        return _main_store.has_data();
    }

    bool Bucket_Dir_Sample_Queue::safe_copy(char *dst, size_t dst_len, const char *src)
    {
        if (!dst || dst_len == 0 || !src)
            return false;

        const size_t n = strnlen(src, dst_len);
        if (n >= dst_len)
            return false;

        memcpy(dst, src, n);
        dst[n] = '\0';
        return true;
    }

    Dev_stuff::Exporter_Interface &Bucket_Dir_Sample_Queue::collision_exporter()
    {
        return _cfg.collision_exporter ? *_cfg.collision_exporter : _exporter;
    }

    bool Bucket_Dir_Sample_Queue::write_one(Detail::Bucket_Dir_Store &store,
                                            Dev_stuff::Exporter_Interface &exporter,
                                            const Samples::Sample_Packet &packet,
                                            bool check_final_exists)
    {
        if (!_fs.is_ready())
            return false;

        char tmp_path[MAX_PATH] = {0};
        char final_path[MAX_PATH] = {0};

        if (!store.make_write_paths(packet.get_epoch_in_micros(),
                                    tmp_path, sizeof(tmp_path),
                                    final_path, sizeof(final_path)))
        {
            return false;
        }

        if (check_final_exists && _fs.exists(final_path))
        {
            return false;
        }

        File f = _fs.open(tmp_path,
                          Backend::FS_Backend_Interface::Open_Mode::WriteTruncate,
                          true);
        if (!f)
        {
            _fs.notify_io_error();
            return false;
        }

        exporter.export_sample_packet(packet, f);

        f.flush();
        f.close();

        if (!_fs.rename(tmp_path, final_path))
        {
            _fs.notify_io_error();
            return false;
        }

        if (!store.commit_push())
        {
            _fs.notify_io_error();
            return false;
        }

        return true;
    }

    bool Bucket_Dir_Sample_Queue::save(const Samples::Sample_Packet &packet)
    {
        _last_save_collision = false;

        if (!_fs.is_ready())
            return false;

        if (write_one(_main_store, _exporter, packet, true))
            return true;

        if (write_one(_collision_store, collision_exporter(), packet, false))
        {
            _last_save_collision = true;
            _collision_save_count++;
            return true;
        }

        return false;
    }

    bool Bucket_Dir_Sample_Queue::open_next(File &out_file,
                                            char *out_id,
                                            size_t out_id_len)
    {
        out_file = File();

        if (!_fs.is_ready())
            return false;

        if (!_main_store.has_data())
            return false;

        char next_path[MAX_PATH];
        next_path[0] = '\0';

        if (!_main_store.peek_next_path(next_path, sizeof(next_path)))
            return false;

        if (!_fs.exists(next_path))
        {
            _fs.notify_io_error();
            return false;
        }

        File f = _fs.open(next_path,
                          Backend::FS_Backend_Interface::Open_Mode::Read,
                          false);
        if (!f)
        {
            _fs.notify_io_error();
            return false;
        }

        if (!safe_copy(_last_opened_next_id, sizeof(_last_opened_next_id), next_path))
        {
            f.close();
            return false;
        }
        _last_next_valid = true;

        if (out_id && out_id_len > 0)
        {
            if (!safe_copy(out_id, out_id_len, next_path))
            {
                f.close();
                return false;
            }
        }

        out_file = f;
        return true;
    }

    bool Bucket_Dir_Sample_Queue::copy_next_to(Print &dst,
                                               size_t &out_len,
                                               char *out_id,
                                               size_t out_id_len)
    {
        out_len = 0;

        if (!_fs.is_ready())
            return false;

        File f;
        char id[MAX_PATH];
        id[0] = '\0';

        if (!open_next(f, id, sizeof(id)))
            return false;

        bool ok = true;
        uint8_t chunk[64];

        while (f.available())
        {
            const int n = f.read(chunk, sizeof(chunk));
            if (n <= 0)
            {
                ok = false;
                break;
            }

            const size_t wrote = dst.write(chunk, (size_t)n);
            if (wrote != (size_t)n)
            {
                ok = false;
                break;
            }

            out_len += wrote;
        }

        f.close();

        if (!ok)
            return false;

        if (out_id && out_id_len > 0)
        {
            if (!safe_copy(out_id, out_id_len, id))
                return false;
        }

        return true;
    }

    bool Bucket_Dir_Sample_Queue::pop_next()
    {
        if (!_fs.is_ready())
            return false;

        if (!_last_next_valid || _last_opened_next_id[0] == '\0')
            return false;

        if (!_fs.remove(_last_opened_next_id))
        {
            _fs.notify_io_error();
            return false;
        }

        if (!_main_store.commit_pop())
        {
            _fs.notify_io_error();
            return false;
        }

        _last_next_valid = false;
        _last_opened_next_id[0] = '\0';
        return true;
    }

    bool Bucket_Dir_Sample_Queue::maintenance_step(uint16_t max_ops)
    {
        const bool main_did_work = maintenance_step_main(max_ops);
        const bool collision_did_work = maintenance_step_collision(max_ops);

        return main_did_work || collision_did_work;
    }

    bool Bucket_Dir_Sample_Queue::maintenance_step_main(uint16_t max_ops)
    {
        return _main_store.maintenance_step(max_ops);
    }

    bool Bucket_Dir_Sample_Queue::maintenance_step_collision(uint16_t max_ops)
    {
        return _collision_store.maintenance_step(max_ops);
    }
}

#endif
