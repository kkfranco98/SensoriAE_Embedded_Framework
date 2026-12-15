#if defined(ESP32)

#include "bucket_dir_store.hpp"

#include <string.h>
#include <stdio.h>

namespace SensoriAE::Storage::Writer::Detail
{
    static const uint32_t STATE_MAGIC = 0x53414553u; // 'S''A''E''S'
    static const uint16_t STATE_VERSION = 1;

    Bucket_Dir_Store::Bucket_Dir_Store(const char *root, uint16_t max_files_per_bucket)
        : _root(root ? root : "/spool"),
          _max_files_per_bucket(max_files_per_bucket ? max_files_per_bucket : 60)
    {
        init_state_empty();
    }

    void Bucket_Dir_Store::init_state_empty()
    {
        memset(&_state, 0, sizeof(_state));
        _state.magic = STATE_MAGIC;
        _state.version = STATE_VERSION;
        _state.valid = 1;
        _state.tail_bucket = 0;
        _state.tail_index = 0;
        _state.crc32 = state_crc32(_state);

        _pending_push_valid = false;
        _pending_pop_valid = false;
    }

    bool Bucket_Dir_Store::begin(Backend::FS_Backend_Interface &fs_backend)
    {
        _fs = &fs_backend;

        if (!ensure_root_exists())
            return false;

        if (!load_state_with_recovery())
        {
            init_state_empty();
            (void)save_state_atomic();
        }
        else if (!recover_finalized_push())
        {
            return false;
        }

        // LIFO repair: se top mancante, tail-- finché consistente.
        repair_top_best_effort();

        // invalida pending
        _pending_push_valid = false;
        _pending_pop_valid = false;

        return true;
    }

    bool Bucket_Dir_Store::ensure_root_exists()
    {
        if (!_fs || !_root)
            return false;

        if (_fs->exists(_root))
            return true;

        return _fs->mkdir(_root);
    }

    bool Bucket_Dir_Store::build_bucket_dir(uint32_t bucket, char *out, size_t max_len) const
    {
        return snprintf(out, max_len, "%s/d_%06lu", _root, (unsigned long)bucket) > 0;
    }

    bool Bucket_Dir_Store::ensure_bucket_dir_exists(uint32_t bucket)
    {
        char dir[64];
        if (!build_bucket_dir(bucket, dir, sizeof(dir)))
            return false;

        if (_fs->exists(dir))
            return true;

        return _fs->mkdir(dir);
    }

    bool Bucket_Dir_Store::build_sample_final_path(uint32_t bucket, uint16_t index, char *out, size_t max_len) const
    {
        char dir[64];
        if (!build_bucket_dir(bucket, dir, sizeof(dir)))
            return false;

        return snprintf(out, max_len, "%s/s_%03u.bin", dir, (unsigned)index) > 0;
    }

    bool Bucket_Dir_Store::build_sample_tmp_path(uint32_t bucket, uint16_t index, int64_t epoch_us, char *out, size_t max_len) const
    {
        char dir[64];
        if (!build_bucket_dir(bucket, dir, sizeof(dir)))
            return false;

        if (epoch_us < 0)
            epoch_us = 0;

        // tmp NON deterministico (include epoch). Senza scan non recuperabile automaticamente.
        return snprintf(out, max_len, "%s/s_%03u__%llu.bin.tmp",
                        dir, (unsigned)index, (unsigned long long)epoch_us) > 0;
    }

    bool Bucket_Dir_Store::build_state_path(bool tmp, char *out, size_t max_len) const
    {
        if (!tmp)
            return snprintf(out, max_len, "%s/state.bin", _root) > 0;
        else
            return snprintf(out, max_len, "%s/state.tmp", _root) > 0;
    }

    bool Bucket_Dir_Store::is_zero_tail() const
    {
        return (_state.tail_bucket == 0 && _state.tail_index == 0);
    }

    bool Bucket_Dir_Store::has_data() const
    {
        return !is_zero_tail();
    }

    uint32_t Bucket_Dir_Store::count() const
    {
        return (_state.tail_bucket * _max_files_per_bucket) + _state.tail_index;
    }

    void Bucket_Dir_Store::advance_tail_one()
    {
        _state.tail_index++;
        if (_state.tail_index >= _max_files_per_bucket)
        {
            _state.tail_index = 0;
            _state.tail_bucket++;
        }
    }

    bool Bucket_Dir_Store::retreat_tail_one()
    {
        if (is_zero_tail())
            return false;

        if (_state.tail_index == 0)
        {
            if (_state.tail_bucket == 0)
                return false; // defensive
            _state.tail_bucket--;
            _state.tail_index = (uint16_t)(_max_files_per_bucket - 1);
        }
        else
        {
            _state.tail_index--;
        }
        return true;
    }

    bool Bucket_Dir_Store::compute_top_pos(uint32_t &out_bucket, uint16_t &out_index) const
    {
        if (is_zero_tail())
            return false;

        out_bucket = _state.tail_bucket;
        out_index = _state.tail_index;

        // top = tail - 1
        if (out_index == 0)
        {
            if (out_bucket == 0)
                return false;
            out_bucket--;
            out_index = (uint16_t)(_max_files_per_bucket - 1);
        }
        else
        {
            out_index--;
        }
        return true;
    }

    bool Bucket_Dir_Store::make_write_paths(int64_t epoch_us,
                                             char *out_tmp, size_t tmp_len,
                                             char *out_final, size_t final_len)
    {
        if (!_fs || !out_tmp || !out_final || tmp_len == 0 || final_len == 0)
            return false;

        const uint32_t b = _state.tail_bucket;
        const uint16_t i = _state.tail_index;

        if (!ensure_bucket_dir_exists(b))
            return false;

        if (!build_sample_tmp_path(b, i, epoch_us, out_tmp, tmp_len))
            return false;

        if (!build_sample_final_path(b, i, out_final, final_len))
            return false;

        _pending_push_valid = true;
        _pending_push_bucket = b;
        _pending_push_index = i;

        return true;
    }

    bool Bucket_Dir_Store::commit_push()
    {
        if (!_pending_push_valid)
            return false;

        // riallinea difensivo
        _state.tail_bucket = _pending_push_bucket;
        _state.tail_index = _pending_push_index;

        // tail++ (abbiamo scritto nella posizione tail corrente)
        advance_tail_one();

        _pending_push_valid = false;

        // invalidiamo pending pop: la pila è cambiata
        _pending_pop_valid = false;

        return save_state_atomic();
    }

    bool Bucket_Dir_Store::peek_next_path(char *out_path, size_t max_len)
    {
        if (!out_path || max_len == 0 || !_fs)
            return false;

        if (!has_data())
            return false;

        uint32_t b;
        uint16_t i;
        if (!compute_top_pos(b, i))
            return false;

        // fissiamo l'elemento promesso
        _pending_pop_valid = true;
        _pending_pop_bucket = b;
        _pending_pop_index = i;

        // path del top
        return build_sample_final_path(b, i, out_path, max_len);
    }

    void Bucket_Dir_Store::best_effort_cleanup_bucket(uint32_t bucket)
    {
        if (!_fs)
            return;

        char dir[64];
        if (!build_bucket_dir(bucket, dir, sizeof(dir)))
            return;

        (void)_fs->rmdir(dir); // best-effort
    }

    bool Bucket_Dir_Store::commit_pop()
    {
        if (!_fs)
            return false;

        if (!_pending_pop_valid)
            return false;

        // Coerenza minimale: il pop deve essere sul top corrente (tail-1)
        // (se qualcosa ha cambiato tail dopo peek)
        uint32_t cur_b;
        uint16_t cur_i;
        if (!compute_top_pos(cur_b, cur_i))
        {
            _pending_pop_valid = false;
            return false;
        }

        if (cur_b != _pending_pop_bucket || cur_i != _pending_pop_index)
        {
            // pop mismatch -> richiede nuovo peek
            _pending_pop_valid = false;
            return false;
        }

        const uint32_t old_top_bucket = cur_b;

        // tail--
        if (!retreat_tail_one())
        {
            _pending_pop_valid = false;
            return false;
        }

        _pending_pop_valid = false;

        // se siamo scesi di bucket, prova a ripulire il bucket alto
        if (_state.tail_bucket < old_top_bucket)
        {
            best_effort_cleanup_bucket(old_top_bucket);
        }

        // reset pulito quando vuoto
        if (is_zero_tail())
        {
            _state.tail_bucket = 0;
            _state.tail_index = 0;
        }

        return save_state_atomic();
    }

    // ---------------- CRC32 ----------------
    uint32_t Bucket_Dir_Store::crc32_compute(const uint8_t *data, size_t len)
    {
        uint32_t crc = 0xFFFFFFFFu;

        for (size_t i = 0; i < len; ++i)
        {
            crc ^= (uint32_t)data[i];
            for (uint8_t b = 0; b < 8; ++b)
            {
                const uint32_t mask = -(int32_t)(crc & 1u);
                crc = (crc >> 1) ^ (0xEDB88320u & mask);
            }
        }

        return ~crc;
    }

    uint32_t Bucket_Dir_Store::state_crc32(const State &s)
    {
        const size_t n = sizeof(State) - sizeof(uint32_t);
        return crc32_compute(reinterpret_cast<const uint8_t *>(&s), n);
    }

    // ---------------- state I/O ----------------
    bool Bucket_Dir_Store::read_state_file(const char *path, State &out)
    {
        if (!_fs || !path)
            return false;

        if (!_fs->exists(path))
            return false;

        File f = _fs->open(path, Backend::FS_Backend_Interface::Open_Mode::Read, false);
        if (!f)
            return false;

        State s{};
        const size_t want = sizeof(State);
        const size_t got = (size_t)f.read((uint8_t *)&s, want);
        f.close();

        if (got != want)
            return false;

        if (s.magic != STATE_MAGIC || s.version != STATE_VERSION || s.valid != 1)
            return false;

        if (state_crc32(s) != s.crc32)
            return false;

        out = s;
        return true;
    }

    bool Bucket_Dir_Store::write_state_file(const char *tmp_path, const State &s)
    {
        File f = _fs->open(tmp_path, Backend::FS_Backend_Interface::Open_Mode::WriteTruncate, true);
        if (!f)
            return false;

        const size_t want = sizeof(State);
        const size_t wrote = (size_t)f.write((const uint8_t *)&s, want);
        f.flush();
        f.close();

        return wrote == want;
    }

    bool Bucket_Dir_Store::promote_tmp_to_bin(const char *tmp_path, const char *bin_path)
    {
        // FAT-friendly: remove(bin) then rename(tmp->bin)
        if (_fs->exists(bin_path))
        {
            if (!_fs->remove(bin_path))
                return false;
        }
        return _fs->rename(tmp_path, bin_path);
    }

    bool Bucket_Dir_Store::load_state_with_recovery()
    {
        char bin_path[64];
        char tmp_path[64];
        if (!build_state_path(false, bin_path, sizeof(bin_path)))
            return false;
        if (!build_state_path(true, tmp_path, sizeof(tmp_path)))
            return false;

        State s{};

        // 1) prova state.bin
        if (read_state_file(bin_path, s))
        {
            _state = s;
            return true;
        }

        // 2) prova state.tmp e promuovi
        if (read_state_file(tmp_path, s))
        {
            if (promote_tmp_to_bin(tmp_path, bin_path))
            {
                _state = s;
                return true;
            }
        }

        return false;
    }

    bool Bucket_Dir_Store::save_state_atomic()
    {
        if (!_fs)
            return false;

        _state.magic = STATE_MAGIC;
        _state.version = STATE_VERSION;
        _state.valid = 1;
        _state.crc32 = state_crc32(_state);

        char tmp_path[64];
        char bin_path[64];

        if (!build_state_path(true, tmp_path, sizeof(tmp_path)))
            return false;
        if (!build_state_path(false, bin_path, sizeof(bin_path)))
            return false;

        if (!write_state_file(tmp_path, _state))
            return false;

        if (!promote_tmp_to_bin(tmp_path, bin_path))
            return false;

        return true;
    }

    bool Bucket_Dir_Store::recover_finalized_push()
    {
        char path[128];
        if (!build_sample_final_path(_state.tail_bucket, _state.tail_index, path, sizeof(path)))
            return false;
        if (!_fs->exists(path))
            return true;

        File sample = _fs->open(path, Backend::FS_Backend_Interface::Open_Mode::Read, false);
        const bool finalized = sample && !sample.isDirectory() && sample.size() > 0;
        if (sample)
            sample.close();
        if (!finalized)
            return false;

        // The sample rename precedes the index write. Recover only the next slot.
        const State previous = _state;
        advance_tail_one();
        if (save_state_atomic())
            return true;

        _state = previous;
        return false;
    }

    void Bucket_Dir_Store::repair_top_best_effort()
    {
        if (!_fs)
            return;

        // In LIFO, l'inconsistenza critica è "tail troppo avanti":
        // se top (tail-1) non esiste, arretriamo tail finché top esiste o diventiamo vuoti.
        while (has_data())
        {
            uint32_t b;
            uint16_t i;
            if (!compute_top_pos(b, i))
                break;

            char top_path[128];
            if (!build_sample_final_path(b, i, top_path, sizeof(top_path)))
                break;

            if (_fs->exists(top_path))
                break; // consistente

            // top manca -> tail--
            if (!retreat_tail_one())
            {
                init_state_empty();
                (void)save_state_atomic();
                break;
            }

            (void)save_state_atomic();
        }

        // reset pulito se vuoto
        if (!has_data())
        {
            _state.tail_bucket = 0;
            _state.tail_index = 0;
            (void)save_state_atomic();
        }
    }

    bool Bucket_Dir_Store::ends_with(const char *s, const char *suffix) const
    {
        if (!s || !suffix)
            return false;
        const size_t sl = strlen(s);
        const size_t su = strlen(suffix);
        if (sl < su)
            return false;
        return (strcmp(s + (sl - su), suffix) == 0);
    }

    bool Bucket_Dir_Store::ensure_lost_found_exists()
    {
        if (_gc_lost_found_ready)
            return true;

        char path[96];
        if (snprintf(path, sizeof(path), "%s/lost+found", _root) <= 0)
            return false;

        if (_fs->exists(path))
        {
            _gc_lost_found_ready = true;
            return true;
        }

        // best-effort mkdir
        if (_fs->mkdir(path))
        {
            _gc_lost_found_ready = true;
            return true;
        }

        // se fallisce, continuiamo senza quarantena (ma allora non spostiamo tmp)
        return false;
    }

    bool Bucket_Dir_Store::gc_try_move_one_tmp_in_bucket(uint32_t bucket)
    {
        char dir[64];
        if (!build_bucket_dir(bucket, dir, sizeof(dir)))
            return false;

        if (!_fs->exists(dir))
            return false;

        File root = _fs->open(dir, Backend::FS_Backend_Interface::Open_Mode::Read, false);
        if (!root || !root.isDirectory())
        {
            if (root)
                root.close();
            return false;
        }

        // Scansiona finché trova il primo *.tmp
        for (File f = root.openNextFile(); f; f = root.openNextFile())
        {
            const char *name = f.name();
            const bool is_dir = f.isDirectory();
            f.close();

            if (!name || is_dir)
                continue;

            if (!ends_with(name, ".tmp"))
                continue;

            // Costruisci from path: dir + "/" + name (name può includere prefissi, ma in SD di solito è relativo)
            char from[160];
            char to[192];

            // Nota: con Arduino FS, f.name() spesso ritorna qualcosa tipo "/spool/d_000000/file.tmp"
            // oppure solo "file.tmp" a seconda del core.
            // Quindi gestiamo entrambi: se name già contiene root, lo usiamo diretto.
            if (name[0] == '/')
            {
                snprintf(from, sizeof(from), "%s", name);
            }
            else
            {
                snprintf(from, sizeof(from), "%s/%s", dir, name);
            }

            if (!ensure_lost_found_exists())
            {
                // niente lost+found => non spostiamo
                return false;
            }

            // destinazione: /root/lost+found/<same filename> (se collide, semplicemente sovrascrive? rename di solito fallisce se esiste)
            // per evitare collisioni: aggiungiamo bucket nel nome
            const char *base = (strrchr(from, '/') ? strrchr(from, '/') + 1 : from);
            snprintf(to, sizeof(to), "%s/lost+found/b%06lu_%s", _root, (unsigned long)bucket, base);

            // Move = rename (stesso filesystem)
            if (_fs->rename(from, to))
            {
                root.close();
                return true; // 1 op fatta
            }

            // se rename fallisce, non insistiamo qui
            root.close();
            return false;
        }

        root.close();
        return false;
    }

    bool Bucket_Dir_Store::gc_try_rmdir_bucket_if_empty(uint32_t bucket)
    {
        char dir[64];
        if (!build_bucket_dir(bucket, dir, sizeof(dir)))
            return false;

        if (!_fs->exists(dir))
            return false;

        File root = _fs->open(dir, Backend::FS_Backend_Interface::Open_Mode::Read, false);
        if (!root || !root.isDirectory())
        {
            if (root)
                root.close();
            return false;
        }

        // Se troviamo QUALSIASI entry (file o dir), non è vuota => stop
        File f = root.openNextFile();
        const bool empty = !f;
        if (f)
            f.close();
        root.close();

        if (!empty)
            return false;

        // Prova a rimuovere
        return _fs->rmdir(dir);
    }

    bool Bucket_Dir_Store::maintenance_step(uint16_t max_ops)
    {
        if (!_fs || max_ops == 0)
            return false;

        // Budget: max_ops operazioni (sposta tmp o rmdir dir)
        uint16_t ops_done = 0;
        bool did_any = false;

        // Per evitare loop infinito se non esistono bucket: dopo tot miss consecutivi facciamo switch/fine.
        uint8_t miss = 0;
        const uint8_t MISS_LIMIT = 8; // conservativo

        while (ops_done < max_ops)
        {
            const uint32_t b = _gc_bucket_hint;

            // se non esiste, avanti
            char dir[64];
            if (!build_bucket_dir(b, dir, sizeof(dir)) || !_fs->exists(dir))
            {
                _gc_bucket_hint++;
                miss++;
                if (miss >= MISS_LIMIT)
                {
                    // Se stiamo cercando tmp, passiamo a cercare dir vuote; se già dir vuote, finiamo.
                    if (_gc_phase == GC_Phase::ScanTmp)
                    {
                        _gc_phase = GC_Phase::ScanEmptyDir;
                        _gc_bucket_hint = 0;
                        miss = 0;
                        continue;
                    }
                    // Fine giro
                    return did_any;
                }
                continue;
            }

            miss = 0;

            bool did = false;

            if (_gc_phase == GC_Phase::ScanTmp)
            {
                did = gc_try_move_one_tmp_in_bucket(b);
                if (did)
                {
                    ops_done++;
                    did_any = true;
                    // restiamo sullo stesso bucket: magari ci sono altri tmp, ma per cooperatività ne facciamo uno solo per call
                    return true;
                }

                // Nessun tmp trovato: passa al bucket successivo
                _gc_bucket_hint++;
                continue;
            }
            else // ScanEmptyDir
            {
                did = gc_try_rmdir_bucket_if_empty(b);
                if (did)
                {
                    ops_done++;
                    did_any = true;
                    // Se rmdir ok, NON incrementiamo troppo: la prossima call può riprovare lo stesso b (ora non esiste) e poi avanti.
                    return true;
                }

                // non vuota o rmdir fail: avanti
                _gc_bucket_hint++;
                continue;
            }
        }

        return did_any;
    }

}

#endif
