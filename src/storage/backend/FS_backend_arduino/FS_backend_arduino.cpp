#if defined(ESP32)

#include "FS_backend_arduino.hpp"

namespace SensoriAE::Storage::Backend
{

    bool FS_Backend_Arduino::begin()
    {
        // No-op intenzionale:
        // L'inizializzazione del filesystem (SD.begin, LittleFS.begin, ecc.)
        // è responsabilità del client.
        return true;
    }

    bool FS_Backend_Arduino::exists(const char *path)
    {
        if (!path || !path[0])
            return false;

        return _fs.exists(path);
    }

    bool FS_Backend_Arduino::mkdir(const char *path)
    {
        if (!path || !path[0])
            return false;

        return _fs.mkdir(path);
    }

    bool FS_Backend_Arduino::remove(const char *path)
    {
        if (!path || !path[0])
            return false;

        return _fs.remove(path);
    }

    bool FS_Backend_Arduino::rmdir(const char *path)
    {
        if (!path || !path[0])
            return false;

        // Nota: generalmente funziona solo se directory vuota.
        return _fs.rmdir(path);
    }

    bool FS_Backend_Arduino::rename(const char *from, const char *to)
    {
        if (!from || !from[0] || !to || !to[0])
            return false;

        return _fs.rename(from, to);
    }

    File FS_Backend_Arduino::open(const char *path,
                                  Open_Mode mode,
                                  bool create)
    {
        if (!path || !path[0])
            return File();

        const char *m = FILE_READ;

        switch (mode)
        {
        case Open_Mode::Read:
            m = FILE_READ; // tipicamente "r"
            break;

        case Open_Mode::WriteTruncate:
            m = "w"; // forza truncate
            break;

        case Open_Mode::Append:
            m = "a";
            break;

        default:
            return File();
        }

        // Se il core supporta open(path, mode, create)
        // (ESP32 Arduino sì), lo usiamo direttamente.
#if defined(ARDUINO_ARCH_ESP32)
        return _fs.open(path, m, create);
#else
        // Fallback generico: emulazione create

        if (!create)
        {
            if (!_fs.exists(path))
                return File();
            return _fs.open(path, m);
        }

        // create == true

        // Per modalità write/append normalmente il file viene creato automaticamente.
        if (mode == Open_Mode::WriteTruncate ||
            mode == Open_Mode::Append)
        {
            return _fs.open(path, m);
        }

        // Caso limite: Read + create
        if (mode == Open_Mode::Read)
        {
            if (!_fs.exists(path))
            {
                // crea file vuoto
                File tmp = _fs.open(path, "w");
                if (!tmp)
                    return File();
                tmp.close();
            }

            return _fs.open(path, FILE_READ);
        }

        return File();
#endif
    }

}

#endif