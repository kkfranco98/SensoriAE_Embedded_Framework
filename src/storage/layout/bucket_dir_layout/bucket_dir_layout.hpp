#pragma once

#if defined(ESP32)


#include "../layout_interface/layout_interface.hpp"
#include "../../backend/FS_backend_interface/FS_backend_interface.hpp"

#include <stdint.h>
#include <stddef.h>

namespace SensoriAE::Storage::Layout
{
    class Bucket_Dir_Layout : public Layout_Interface
    {
    public:
#pragma pack(push, 1)
        struct State
        {
            uint32_t magic;   // 'S''A''E''S'
            uint16_t version; // 1
            uint8_t valid;    // 1
            uint8_t _pad0;

            uint32_t tail_bucket; // next free (LIFO stack top is tail-1)
            uint16_t tail_index;  // next free
            uint16_t _pad1;

            uint32_t crc32;
        };
#pragma pack(pop)

        explicit Bucket_Dir_Layout(const char *root = "/spool",
                                   uint16_t max_files_per_bucket = 60);

        Bucket_Dir_Layout(const Bucket_Dir_Layout &) = delete;
        Bucket_Dir_Layout(Bucket_Dir_Layout &&) = delete;
        Bucket_Dir_Layout &operator=(const Bucket_Dir_Layout &) = delete;
        Bucket_Dir_Layout &operator=(Bucket_Dir_Layout &&) = delete;

        bool begin(Backend::FS_Backend_Interface &fs_backend) override;

        bool make_write_paths(int64_t epoch_us,
                              char *out_tmp_path, size_t tmp_max_len,
                              char *out_final_path, size_t final_max_len) override;

        bool commit_push() override;

        bool peek_next_path(char *out_path, size_t max_len) override;

        bool commit_pop() override;

        bool has_data() const override;

        bool maintenance_step(uint16_t max_ops = 1) override;

    private:
        Backend::FS_Backend_Interface *_fs = nullptr;

        const char *_root = "/spool";
        uint16_t _max_files_per_bucket = 60;

        State _state{};

        // pending push
        bool _pending_push_valid = false;
        uint32_t _pending_push_bucket = 0;
        uint16_t _pending_push_index = 0;

        // pending pop (freeze which element we promised as "next")
        bool _pending_pop_valid = false;
        uint32_t _pending_pop_bucket = 0;
        uint16_t _pending_pop_index = 0;

        // --- state ---
        void init_state_empty();
        bool load_state_with_recovery();
        bool save_state_atomic();

        // --- path helpers ---
        bool build_bucket_dir(uint32_t bucket, char *out, size_t max_len) const;
        bool build_sample_final_path(uint32_t bucket, uint16_t index, char *out, size_t max_len) const;
        bool build_sample_tmp_path(uint32_t bucket, uint16_t index, int64_t epoch_us, char *out, size_t max_len) const;
        bool build_state_path(bool tmp, char *out, size_t max_len) const;

        bool ensure_root_exists();
        bool ensure_bucket_dir_exists(uint32_t bucket);

        // --- tail arithmetic (LIFO stack) ---
        bool is_zero_tail() const;
        void advance_tail_one(); // tail++
        bool retreat_tail_one(); // tail-- (false if already zero)

        bool compute_top_pos(uint32_t &out_bucket, uint16_t &out_index) const;

        // --- repair ---
        void repair_top_best_effort();

        // --- cleanup ---
        void best_effort_cleanup_bucket(uint32_t bucket);

        // --- CRC32 ---
        static uint32_t crc32_compute(const uint8_t *data, size_t len);
        static uint32_t state_crc32(const State &s);

        // --- state I/O ---
        bool read_state_file(const char *path, State &out);
        bool write_state_file(const char *tmp_path, const State &s);
        bool promote_tmp_to_bin(const char *tmp_path, const char *bin_path);

        // --- GC state (RAM only, opzionale ma utile) ---
        enum class GC_Phase : uint8_t
        {
            ScanTmp = 0,
            ScanEmptyDir = 1
        };

        GC_Phase _gc_phase = GC_Phase::ScanTmp;
        uint32_t _gc_bucket_hint = 0;
        bool _gc_lost_found_ready = false;

        // helpers GC
        bool ensure_lost_found_exists();
        bool ends_with(const char *s, const char *suffix) const;
        bool gc_try_move_one_tmp_in_bucket(uint32_t bucket);
        bool gc_try_rmdir_bucket_if_empty(uint32_t bucket);
    };
};

#endif