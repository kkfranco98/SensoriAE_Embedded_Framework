#if defined(ESP32)

#include "sample_packet_saver.hpp"
#include <string.h>

namespace SensoriAE::Storage
{
    Sample_Packet_Saver::Sample_Packet_Saver(Backend::FS_Backend_Interface &fs_backend,
                                             Layout::Layout_Interface &main_layout,
                                             Dev_stuff::Exporter_Interface &main_exporter,
                                             Layout::Layout_Interface &collision_layout,
                                             Dev_stuff::Exporter_Interface &collision_exporter)
        : _fs(fs_backend),
          _main_layout(main_layout),
          _main_exporter(main_exporter),
          _collision_layout(collision_layout),
          _collision_exporter(collision_exporter),
          _last_next_valid(false),
          _last_save_collision(false),
          _collision_save_count(0)
    {
        _last_opened_next_path[0] = '\0';
    }

    bool Sample_Packet_Saver::begin()
    {
        if (!_fs.begin())
            return false;

        // NB: layout.begin richiede I/O. Se SD non pronta, fallirà.
        if (!_main_layout.begin(_fs))
            return false;

        if (!_collision_layout.begin(_fs))
            return false;

        _last_next_valid = false;
        _last_opened_next_path[0] = '\0';
        _last_save_collision = false;
        _collision_save_count = 0;

        return true;
    }

    bool Sample_Packet_Saver::has_data() const
    {
        return _main_layout.has_data();
    }

    bool Sample_Packet_Saver::safe_copy(char *dst, size_t dst_len, const char *src)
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

    bool Sample_Packet_Saver::write_one(Layout::Layout_Interface &layout,
                                        Dev_stuff::Exporter_Interface &exporter,
                                        const Samples::Sample_Packet &packet,
                                        bool check_final_exists)
    {
        // Se backend non pronto: niente I/O
        if (!_fs.is_ready())
            return false;

        char tmp_path[MAX_PATH] = {0};
        char final_path[MAX_PATH] = {0};

        if (!layout.make_write_paths(packet.get_epoch_in_micros(),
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

        if (!layout.commit_push())
        {
            // commit_push fallisce tipicamente per I/O su state.bin
            _fs.notify_io_error();
            return false;
        }

        return true;
    }

    bool Sample_Packet_Saver::save(const Samples::Sample_Packet &packet)
    {
        _last_save_collision = false;

        // Se SD down, NON tentiamo collision layout: è lo stesso backend.
        // (Se un giorno collision fosse su altro FS, allora cambia.)
        if (!_fs.is_ready())
            return false;

        if (write_one(_main_layout, _main_exporter, packet, true))
            return true;

        if (write_one(_collision_layout, _collision_exporter, packet, false))
        {
            _last_save_collision = true;
            _collision_save_count++;
            return true;
        }

        return false;
    }

    bool Sample_Packet_Saver::open_next(File &out_file,
                                        char *out_path,
                                        size_t out_path_len)
    {
        out_file = File();

        if (!_fs.is_ready())
            return false;

        if (!_main_layout.has_data())
            return false;

        char next_path[MAX_PATH];
        next_path[0] = '\0';

        if (!_main_layout.peek_next_path(next_path, sizeof(next_path)))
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

        if (!safe_copy(_last_opened_next_path, sizeof(_last_opened_next_path), next_path))
        {
            f.close();
            return false;
        }
        _last_next_valid = true;

        if (out_path && out_path_len > 0)
        {
            if (!safe_copy(out_path, out_path_len, next_path))
            {
                f.close();
                return false;
            }
        }

        out_file = f;
        return true;
    }

    bool Sample_Packet_Saver::copy_next_to(Print &dst,
                                           size_t &out_len,
                                           char *out_path,
                                           size_t out_path_len)
    {
        out_len = 0;

        if (!_fs.is_ready())
            return false;

        File f;
        char path[MAX_PATH];
        path[0] = '\0';

        if (!open_next(f, path, sizeof(path)))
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

        if (out_path && out_path_len > 0)
        {
            if (!safe_copy(out_path, out_path_len, path))
                return false;
        }

        return true;
    }

    bool Sample_Packet_Saver::pop_next()
    {
        if (!_fs.is_ready())
            return false;

        if (!_last_next_valid || _last_opened_next_path[0] == '\0')
            return false;

        if (!_fs.remove(_last_opened_next_path))
        {
            _fs.notify_io_error();
            return false;
        }

        if (!_main_layout.commit_pop())
        {
            _fs.notify_io_error();
            return false;
        }

        _last_next_valid = false;
        _last_opened_next_path[0] = '\0';
        return true;
    }
}

#endif