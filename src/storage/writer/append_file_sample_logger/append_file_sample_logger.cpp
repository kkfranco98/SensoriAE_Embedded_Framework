#if defined(ESP32)

#include "append_file_sample_logger.hpp"

#include <string.h>

namespace SensoriAE::Storage::Writer
{
    Append_File_Sample_Logger::Append_File_Sample_Logger(
        Backend::FS_Backend_Interface &fs_backend,
        Dev_stuff::Exporter_Interface &exporter,
        const Config &cfg)
        : _fs(fs_backend),
          _exporter(exporter),
          _cfg(cfg)
    {
    }

    Append_File_Sample_Logger::Append_File_Sample_Logger(
        Backend::FS_Backend_Interface &fs_backend,
        Dev_stuff::Exporter_Interface &exporter,
        const char *path)
        : _fs(fs_backend),
          _exporter(exporter)
    {
        _cfg.path = path ? path : "/samples.bin";
    }

    bool Append_File_Sample_Logger::begin()
    {
        if (!_fs.begin())
            return false;

        if (!valid_path())
            return false;

        if (_cfg.create_parent_dirs)
        {
            if (!ensure_parent_dirs())
                return false;
        }

        return true;
    }

    bool Append_File_Sample_Logger::print_file_to(Print &dst,
                                                  size_t max_bytes,
                                                  bool print_header)
    {
        if (!_fs.is_ready())
            return false;

        if (!valid_path())
            return false;

        if (!_fs.exists(_cfg.path))
            return false;

        File f = _fs.open(_cfg.path,
                          Backend::FS_Backend_Interface::Open_Mode::Read,
                          false);

        if (!f)
        {
            on_io_error();
            return false;
        }

        if (print_header)
        {
            dst.println();
            dst.println("========== APPEND FILE LOGGER DUMP ==========");
            dst.print("Path: ");
            dst.println(_cfg.path);
            dst.print("Size: ");
            dst.print((uint32_t)f.size());
            dst.println(" bytes");

            if (max_bytes > 0)
            {
                dst.print("Max dump: ");
                dst.print((uint32_t)max_bytes);
                dst.println(" bytes");
            }

            dst.println("---------------------------------------------");
        }

        uint8_t buffer[64];
        size_t total_read = 0;

        while (f.available())
        {
            size_t to_read = sizeof(buffer);

            if (max_bytes > 0)
            {
                const size_t remaining = max_bytes - total_read;

                if (remaining == 0)
                    break;

                if (remaining < to_read)
                    to_read = remaining;
            }

            const int n = f.read(buffer, to_read);

            if (n <= 0)
                break;

            const size_t wrote = dst.write(buffer, (size_t)n);

            total_read += (size_t)n;

            if (wrote != (size_t)n)
            {
                f.close();
                return false;
            }

            delay(1); // evita watchdog se il file è grande
        }

        f.close();

        if (print_header)
        {
            dst.println();
            dst.println("---------------------------------------------");
            dst.print("Dumped bytes: ");
            dst.println((uint32_t)total_read);
            dst.println("========== END APPEND FILE LOGGER DUMP ======");
        }

        return true;
    }

    bool Append_File_Sample_Logger::valid_path() const
    {
        return (_cfg.path && _cfg.path[0]);
    }

    void Append_File_Sample_Logger::on_io_error()
    {
        _error_count++;
        _fs.notify_io_error();
    }

    bool Append_File_Sample_Logger::save(const Samples::Sample_Packet &packet)
    {
        if (!_fs.is_ready())
            return false;

        if (!valid_path())
            return false;

        File f = _fs.open(_cfg.path,
                          Backend::FS_Backend_Interface::Open_Mode::Append,
                          true);

        if (!f)
        {
            on_io_error();
            return false;
        }

        _exporter.export_sample_packet(packet, f);

        if (_cfg.append_newline_after_record)
        {
            const size_t wrote = f.write((const uint8_t *)"\n", 1);
            if (wrote != 1)
            {
                f.close();
                on_io_error();
                return false;
            }
        }

        if (_cfg.flush_each_save)
        {
            f.flush();
        }

        f.close();

        _save_count++;
        return true;
    }

    bool Append_File_Sample_Logger::ensure_parent_dirs()
    {
        if (!valid_path())
            return false;

        char dir[MAX_PATH];

        const size_t len = strnlen(_cfg.path, MAX_PATH);
        if (len == 0 || len >= MAX_PATH)
            return false;

        memcpy(dir, _cfg.path, len);
        dir[len] = '\0';

        char *last_slash = strrchr(dir, '/');

        // Nessuna directory parent.
        if (!last_slash)
            return true;

        // Path tipo "/file.bin": parent = "/"
        if (last_slash == dir)
            return true;

        *last_slash = '\0';

        return ensure_dir_recursive(dir);
    }

    bool Append_File_Sample_Logger::ensure_dir_recursive(const char *dir_path)
    {
        if (!dir_path || !dir_path[0])
            return false;

        if (_fs.exists(dir_path))
            return true;

        char tmp[MAX_PATH];

        const size_t len = strnlen(dir_path, MAX_PATH);
        if (len == 0 || len >= MAX_PATH)
            return false;

        memcpy(tmp, dir_path, len);
        tmp[len] = '\0';

        // Crea progressivamente:
        // "/DBG/log" -> "/DBG" poi "/DBG/log"
        for (char *p = tmp + 1; *p; ++p)
        {
            if (*p == '/')
            {
                *p = '\0';

                if (!_fs.exists(tmp))
                {
                    if (!_fs.mkdir(tmp))
                    {
                        return false;
                    }
                }

                *p = '/';
            }
        }

        if (!_fs.exists(tmp))
        {
            if (!_fs.mkdir(tmp))
                return false;
        }

        return true;
    }
}

#endif