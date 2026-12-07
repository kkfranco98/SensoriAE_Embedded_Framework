#pragma once

#if defined(ESP32)


#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>

#include "../FS_backend_interface/FS_backend_interface.hpp"

namespace SensoriAE::Storage::Backend // TODO: da ricontrollare perché l'ho lasciata indietro
{
    class FS_Backend_SD_Managed : public FS_Backend_Interface
    {
    public:
        struct Config
        {
            int cs = 5;
            int sck = 18;
            int miso = 19;
            int mosi = 23;

            // Frequenze in ordine di tentativo
            uint32_t freqs_hz[3] = {20000000UL, 10000000UL, 4000000UL};

            // Retry/backoff
            uint32_t retry_base_ms = 2000;
            uint32_t retry_max_ms = 60000;

            // Health check
            uint32_t health_period_ms = 10000;
            const char *health_path = "/.health";

            Config() {}
        };

        FS_Backend_SD_Managed(SPIClass &spi, const Config &cfg = Config());

        bool begin() override;
        void tick() override;
        bool is_ready() override;
        void notify_io_error() override;

        bool exists(const char *path) override;
        bool mkdir(const char *path) override;
        bool remove(const char *path) override;
        bool rmdir(const char *path) override;
        bool rename(const char *from, const char *to) override;

        File open(const char *path, Open_Mode mode, bool create) override;

    private:
        bool try_mount_once_();
        void schedule_retry_(uint32_t now);

        bool health_check_();
        bool ensure_health_file_();

        static bool time_reached_(uint32_t now, uint32_t target);

    private:
        SPIClass &_spi;
        Config _cfg;

        bool _mounted = false;
        bool _recover_requested = true;

        uint32_t _next_retry_ms = 0;
        uint32_t _retry_delay_ms = 0;
        uint32_t _next_health_ms = 0;
    };
}

#endif