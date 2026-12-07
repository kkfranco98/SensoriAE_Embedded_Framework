#pragma once

#if defined(ESP32)


#include <Arduino.h>
#include <FS.h>

namespace SensoriAE::Storage::Backend
{
    /**
     * FS_Backend_Interface
     * ----------
     * Interfaccia astratta che rappresenta un filesystem.
     *
     * Serve per:
     *  - disaccoppiare Sample_Packet_Saver/Layout dal tipo concreto di FS
     *  - poter usare SD, LittleFS, SPIFFS, ecc.
     *  - eventualmente mockare per test
     *
     * NON conosce:
     *  - Sample_Packet
     *  - layout minute
     *  - exporter
     */
    class FS_Backend_Interface
    {
    public:
        virtual ~FS_Backend_Interface() {}

        /// Inizializzazione backend (può montare FS oppure essere no-op).
        virtual bool begin() = 0;

        /// Tick cooperativo: retry/backoff/health-check (default: no-op).
        virtual void tick() {}

        /// True se il backend è pronto a fare I/O (default: true).
        virtual bool is_ready() { return true; }

        /// Notifica al backend che c'è stato un errore I/O (default: no-op).
        virtual void notify_io_error() {}

        virtual bool exists(const char *path) = 0;
        virtual bool mkdir(const char *path) = 0;
        virtual bool remove(const char *path) = 0;
        virtual bool rmdir(const char *path) = 0;
        virtual bool rename(const char *from, const char *to) = 0;

        /**
         * Modalità di apertura file (typed, niente stringhe "r"/"w"/"a"...).
         *
         * Nota:
         *  - Le semantiche sono definite da noi, e il backend concreto fa il mapping
         *    sulle API reali disponibili (Arduino FS / ESP32 FS / ecc).
         */
        enum class Open_Mode : uint8_t
        {
            Read,          ///< Lettura (fallback tipico: "r")
            WriteTruncate, ///< Scrittura con truncate/overwrite (fallback tipico: "w")
            Append         ///< Append in fondo (fallback tipico: "a")
            // ReadWrite volutamente omesso: non serve per lo storage attuale
            // ed è più difficile da mappare in modo coerente tra FS diversi.
        };

        /**
         * Apre un file.
         *
         * @param path   Path assoluto o relativo, dipende dal FS sottostante.
         * @param mode   Modalità typed.
         * @param create Se true: se il file non esiste, il backend deve cercare di crearlo
         *               (emulabile anche se l'API concreta non supporta "create").
         *
         * Note:
         *  - create + Read è un caso limite: il backend può emularlo creando un file vuoto
         *    e riaprendolo in lettura, oppure può fallire (scelta del backend concreto).
         *  - In ogni caso, su errore deve ritornare un File invalido (File()).
         */
        virtual File open(const char *path, Open_Mode mode, bool create) = 0;
    };

}

#endif