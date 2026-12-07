#pragma once

#if defined(ESP32)


#include <Arduino.h>

namespace SensoriAE::Storage::Backend
{
    class FS_Backend_Interface;
}

namespace SensoriAE::Storage::Layout
{
    /**
     * Layout_Interface (policy-agnostic)
     *
     * Il saver non deve sapere se FIFO/LIFO.
     * Il layout decide quale elemento è "next" da consumare.
     */
    class Layout_Interface
    {
    public:
        virtual ~Layout_Interface() {}

        virtual bool begin(Backend::FS_Backend_Interface &fs_backend) = 0;

        // Producer (push)
        virtual bool make_write_paths(int64_t epoch_us,
                                      char *out_tmp_path, size_t tmp_max_len,
                                      char *out_final_path, size_t final_max_len) = 0;

        virtual bool commit_push() = 0;

        // Consumer (pop) - policy-defined
        virtual bool peek_next_path(char *out_path, size_t max_len) = 0;

        virtual bool commit_pop() = 0;

        virtual bool has_data() const = 0;

        /**
         * Maintenance / GC cooperativo.
         * Ogni chiamata dovrebbe fare poco (max_ops) e tornare.
         * Default: no-op (layout che non supportano GC).
         */
        virtual bool maintenance_step(uint16_t max_ops = 1)
        {
            (void)max_ops;
            return false;
        }
    };
}

#endif