#pragma once

#if defined(ESP32)


#include <Arduino.h>
#include <FS.h>

#include "../FS_backend_interface/FS_backend_interface.hpp"

namespace SensoriAE::Storage::Backend
{
    /**
     * FS_Backend_Arduino
     * -----------------
     * Adapter sopra fs::FS (ESP32 Arduino core).
     *
     * - Compatibile con SD, SD_MMC, LittleFS, SPIFFS.
     * - NON chiama SD.begin() o LittleFS.begin().
     * - L’inizializzazione del filesystem è responsabilità del client.
     *
     * Implementa:
     *   - Open_Mode typed
     *   - Fallback emulazione "create" se necessario
     */
    class FS_Backend_Arduino : public FS_Backend_Interface
    {
    public:
        explicit FS_Backend_Arduino(fs::FS &fs_backend) : _fs(fs_backend) {}

        bool begin() override;

        bool exists(const char *path) override;
        bool mkdir(const char *path) override;
        bool remove(const char *path) override;
        bool rmdir(const char *path) override;
        bool rename(const char *from, const char *to) override;

        File open(const char *path,
                  Open_Mode mode,
                  bool create) override;

        // tick/is_ready/notify_io_error: eredita default (no-op / true)

    private:
        fs::FS &_fs;
    };

}

#endif