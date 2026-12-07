#if defined(ESP32)


#include "FS_backend_sd_managed.hpp"

namespace SensoriAE::Storage::Backend
{
    FS_Backend_SD_Managed::FS_Backend_SD_Managed(SPIClass &spi, const Config &cfg)
        : _spi(spi), _cfg(cfg)
    {
        _retry_delay_ms = _cfg.retry_base_ms;
    }

    bool FS_Backend_SD_Managed::begin()
    {
        _mounted = false;
        _recover_requested = true;

        _next_retry_ms = 0;
        _next_health_ms = 0;
        _retry_delay_ms = _cfg.retry_base_ms;

        const bool ok = try_mount_once_();
        _mounted = ok;
        _recover_requested = !ok;

        const uint32_t now = millis();
        if (ok)
            _next_health_ms = now + _cfg.health_period_ms;
        else
            schedule_retry_(now);

        return ok;
    }

    void FS_Backend_SD_Managed::tick()
    {
        const uint32_t now = millis();

        // Retry mount se richiesto / non montata
        if ((_recover_requested || !_mounted) && time_reached_(now, _next_retry_ms))
        {
            const bool ok = try_mount_once_();
            _mounted = ok;
            _recover_requested = !ok;

            if (ok)
            {
                _retry_delay_ms = _cfg.retry_base_ms;
                _next_health_ms = now + _cfg.health_period_ms;
            }
            else
            {
                schedule_retry_(now);
            }
        }

        // Health check periodico (solo se montata)
        if (_mounted && time_reached_(now, _next_health_ms))
        {
            _next_health_ms = now + _cfg.health_period_ms;

            if (!health_check_())
            {
                _mounted = false;
                _recover_requested = true;
                _next_retry_ms = now; // riprova subito
            }
        }
    }

    void FS_Backend_SD_Managed::notify_io_error()
    {
        _recover_requested = true;
        _next_retry_ms = millis();
    }

    bool FS_Backend_SD_Managed::exists(const char *path)
    {
        if (!_mounted || !path || !path[0])
            return false;
        return SD.exists(path);
    }

    bool FS_Backend_SD_Managed::mkdir(const char *path)
    {
        if (!_mounted || !path || !path[0])
            return false;
        const bool ok = SD.mkdir(path);
        if (!ok)
            notify_io_error();
        return ok;
    }

    bool FS_Backend_SD_Managed::remove(const char *path)
    {
        if (!_mounted || !path || !path[0])
            return false;
        const bool ok = SD.remove(path);
        if (!ok)
            notify_io_error();
        return ok;
    }

    bool FS_Backend_SD_Managed::rmdir(const char *path)
    {
        if (!_mounted || !path || !path[0])
            return false;
        const bool ok = SD.rmdir(path);
        if (!ok)
            notify_io_error();
        return ok;
    }

    bool FS_Backend_SD_Managed::rename(const char *from, const char *to)
    {
        if (!_mounted || !from || !from[0] || !to || !to[0])
            return false;
        const bool ok = SD.rename(from, to);
        if (!ok)
            notify_io_error();
        return ok;
    }

    File FS_Backend_SD_Managed::open(const char *path, Open_Mode mode, bool create)
    {
        if (!_mounted || !path || !path[0])
            return File();

        const char *m = FILE_READ;

        switch (mode)
        {
        case Open_Mode::Read:
            m = FILE_READ;
            break;
        case Open_Mode::WriteTruncate:
            m = "w";
            break;
        case Open_Mode::Append:
            m = "a";
            break;
        default:
            return File();
        }

#if defined(ARDUINO_ARCH_ESP32)
        File f = SD.open(path, m, create);
#else
        // Fallback generico
        if (!create)
        {
            if (!SD.exists(path))
                return File();
            File f = SD.open(path, m);
            if (!f)
                notify_io_error();
            return f;
        }

        if (mode == Open_Mode::WriteTruncate || mode == Open_Mode::Append)
        {
            File f = SD.open(path, m);
            if (!f)
                notify_io_error();
            return f;
        }

        if (mode == Open_Mode::Read)
        {
            if (!SD.exists(path))
            {
                File tmp = SD.open(path, "w");
                if (!tmp)
                {
                    notify_io_error();
                    return File();
                }
                tmp.close();
            }
            File f = SD.open(path, FILE_READ);
            if (!f)
                notify_io_error();
            return f;
        }

        return File();
#endif

        // ESP32 path
        // Se fallisce, segnala errore
        // (nota: per alcuni errori SD.open ritorna invalido)
        // e la SD potrebbe essere "down" => recovery.
#if defined(ARDUINO_ARCH_ESP32)
        // Se siamo qui, f è già creato
        // (ma non abbiamo salvato la variabile in questo ramo)
        // Quindi duplico in modo semplice:
        File f2 = SD.open(path, m, create);
        if (!f2)
            notify_io_error();
        return f2;
#endif
    }

    bool FS_Backend_SD_Managed::try_mount_once_()
    {
        // IMPORTANTE: assumiamo che non ci siano File aperti altrove.
        SD.end();
        _spi.end();
        delay(10);

        _spi.begin(_cfg.sck, _cfg.miso, _cfg.mosi, _cfg.cs);
        delay(20);

        for (int i = 0; i < 3; ++i)
        {
            if (SD.begin(_cfg.cs, _spi, _cfg.freqs_hz[i]))
            {
                ensure_health_file_();
                return true;
            }
        }
        return false;
    }

    void FS_Backend_SD_Managed::schedule_retry_(uint32_t now)
    {
        _next_retry_ms = now + _retry_delay_ms;
        _retry_delay_ms = (_retry_delay_ms < _cfg.retry_max_ms / 2)
                              ? (_retry_delay_ms * 2UL)
                              : _cfg.retry_max_ms;
    }

    bool FS_Backend_SD_Managed::health_check_()
    {
        // Check leggero: esistenza file canarino
        if (SD.exists(_cfg.health_path))
            return true;

        return ensure_health_file_();
    }

    bool FS_Backend_SD_Managed::ensure_health_file_()
    {
        if (SD.exists(_cfg.health_path))
            return true;

        File f = SD.open(_cfg.health_path, FILE_WRITE);
        if (!f)
            return false;

        f.println("ok");
        f.close();

        return SD.exists(_cfg.health_path);
    }

    bool FS_Backend_SD_Managed::time_reached_(uint32_t now, uint32_t target)
    {
        return (int32_t)(now - target) >= 0;
    }

    bool FS_Backend_SD_Managed::is_ready()
    {
        if (!_mounted)
            return false;

        // Check leggero: proviamo a verificare il file health
        if (!SD.exists(_cfg.health_path))
        {
            // prova a ricrearlo
            if (!ensure_health_file_())
            {
                // la SD non risponde davvero
                _mounted = false;
                _recover_requested = true;
                _next_retry_ms = millis();
                return false;
            }
        }

        return true;
    }

}

#endif