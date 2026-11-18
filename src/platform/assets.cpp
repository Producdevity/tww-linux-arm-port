// The data arrays the game's code carries in main.dol and its RELs (display lists, textures,
// vertex tables), read from the player's extracted disc at start-up. The executable holds their
// declarations only (the stub headers SwitchWaker's gen_asset_stubs.py writes from the
// decompilation's configuration). Adapted from SwitchWaker's pc_assets.cpp (MIT).
#include "platform/assets.hpp"

#include "starlet/disc/sha1.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

enum CosAssetKind { COS_ASSET_RAW = 0, COS_ASSET_F32 = 1 };

struct Row {
    const char* name;
    const char* file;      // disc path ("" = main.dol)
    const char* arc_file;  // path inside that RARC ("" = the file itself)
    std::uint32_t section; // REL section (0: offset is a main.dol address)
    std::uint32_t offset;
    std::uint32_t size;
    int kind;
    const char* sha1; // of the decompressed main.dol or REL
};

const Row rows[] = {
#define COS_ASSET_ROW(name, file, arc, section, offset, size, kind, sha) {name, file, arc, section, offset, size, kind, sha},
#include "assets/cos_asset_table.inc"
#undef COS_ASSET_ROW
};
constexpr std::uint32_t row_count = sizeof rows / sizeof rows[0];

struct Pending {
    void* array;
    std::uint32_t size;
    std::uint32_t id;
};

struct State {
    std::mutex lock;
    bool loaded = false;
    std::vector<std::vector<std::uint8_t>> data;
    std::vector<Pending> pending;
    std::uint32_t filled = 0;
};

State& state() {
    static State* s = new State;
    return *s;
}

std::uint32_t rd32(const std::uint8_t* p) { return std::uint32_t(p[0]) << 24 | std::uint32_t(p[1]) << 16 | std::uint32_t(p[2]) << 8 | p[3]; }
std::uint16_t rd16(const std::uint8_t* p) { return std::uint16_t(p[0] << 8 | p[1]); }

[[noreturn]] void disc_error(const std::string& what) {
    throw std::runtime_error(what + " (the game's data arrays come from the GZLE01 revision 0 disc)");
}

bool yaz0_expand(const std::uint8_t* src, std::size_t length, std::vector<std::uint8_t>& out) {
    if (length < 16 || std::memcmp(src, "Yaz0", 4) != 0) return false;
    const std::uint32_t size = rd32(src + 4);
    out.assign(size, 0);
    std::size_t sp = 16;
    std::uint32_t dp = 0;
    while (dp < size) {
        if (sp >= length) return false;
        std::uint8_t code = src[sp++];
        for (int bit = 0; bit < 8 && dp < size; ++bit, code <<= 1) {
            if (code & 0x80) {
                if (sp >= length) return false;
                out[dp++] = src[sp++];
                continue;
            }
            if (sp + 1 >= length) return false;
            const std::uint32_t distance = ((std::uint32_t(src[sp] & 0x0F) << 8) | src[sp + 1]) + 1;
            std::uint32_t n = src[sp] >> 4;
            sp += 2;
            if (n == 0) {
                if (sp >= length) return false;
                n = src[sp++] + 0x12;
            } else {
                n += 2;
            }
            if (distance > dp || dp + n > size) return false;
            for (std::uint32_t i = 0; i < n; ++i, ++dp) out[dp] = out[dp - distance];
        }
    }
    return true;
}

bool read_file(const std::string& path, std::vector<std::uint8_t>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::vector<std::uint8_t> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (file.size() >= 4 && std::memcmp(file.data(), "Yaz0", 4) == 0) return yaz0_expand(file.data(), file.size(), out);
    out = std::move(file);
    return true;
}

bool rarc_find(const std::vector<std::uint8_t>& arc, const char* want, std::vector<std::uint8_t>& out) {
    const std::uint8_t* b = arc.data();
    const std::size_t length = arc.size();
    if (length < 0x40 || std::memcmp(b, "RARC", 4) != 0) return false;
    const std::uint32_t header_length = rd32(b + 0x08), file_data = rd32(b + 0x0C);
    const std::uint8_t* info = b + header_length;
    const std::uint32_t node_count = rd32(info), node_offset = rd32(info + 4), entry_count = rd32(info + 8),
                        entry_offset = rd32(info + 0x0C), string_offset = rd32(info + 0x14);
    if (header_length + std::uint64_t(node_offset) + node_count * 0x10ull > length ||
        header_length + std::uint64_t(entry_offset) + entry_count * 0x14ull > length ||
        header_length + std::uint64_t(string_offset) > length)
        return false;
    const char* strings = reinterpret_cast<const char*>(info) + string_offset;
    const std::size_t strings_length = length - header_length - string_offset;
    const std::uint8_t* data = b + header_length + file_data;
    const std::size_t data_length = length - header_length - file_data;
    std::uint32_t node = 0;
    const char* p = want;
    if (node_count > 0) {
        const std::uint32_t root_name = rd32(info + node_offset + 4);
        const char* slash = std::strchr(p, '/');
        if (slash && root_name < strings_length &&
            strnlen(strings + root_name, strings_length - root_name) == std::size_t(slash - p) &&
            std::memcmp(strings + root_name, p, std::size_t(slash - p)) == 0)
            p = slash + 1;
    }
    for (int depth = 0; depth < 16 && node < node_count; ++depth) {
        const char* slash = std::strchr(p, '/');
        const std::size_t part = slash ? std::size_t(slash - p) : std::strlen(p);
        const std::uint8_t* n = info + node_offset + node * 0x10;
        const std::uint16_t count = rd16(n + 0x0A);
        const std::uint32_t first = rd32(n + 0x0C);
        bool found = false;
        for (std::uint32_t k = first; k < first + count && k < entry_count; ++k) {
            const std::uint8_t* e = info + entry_offset + k * 0x14;
            const std::uint32_t type_name = rd32(e + 4);
            const std::uint32_t name_offset = type_name & 0xFFFFFF;
            if (name_offset >= strings_length) continue;
            const char* name = strings + name_offset;
            if (strnlen(name, strings_length - name_offset) != part || std::memcmp(name, p, part) != 0) continue;
            const std::uint8_t flags = std::uint8_t(type_name >> 24);
            const std::uint32_t offset = rd32(e + 8), size = rd32(e + 0x0C);
            if (slash) {
                if (!(flags & 0x02)) return false;
                node = offset;
                p = slash + 1;
                found = true;
                break;
            }
            if ((flags & 0x02) || std::uint64_t(offset) + size > data_length) return false;
            if (size >= 4 && std::memcmp(data + offset, "Yaz0", 4) == 0) return yaz0_expand(data + offset, size, out);
            out.assign(data + offset, data + offset + size);
            return true;
        }
        if (!found) return false;
    }
    return false;
}

const std::uint8_t* dol_bytes(const std::vector<std::uint8_t>& dol, std::uint32_t address, std::uint32_t size) {
    if (dol.size() < 0x100) return nullptr;
    for (int i = 0; i < 18; ++i) {
        const std::uint32_t offset = rd32(dol.data() + 4 * i), base = rd32(dol.data() + 0x48 + 4 * i),
                            length = rd32(dol.data() + 0x90 + 4 * i);
        if (length == 0 || address < base || std::uint64_t(address) + size > std::uint64_t(base) + length) continue;
        if (std::uint64_t(offset) + (address - base) + size > dol.size()) return nullptr;
        return dol.data() + offset + (address - base);
    }
    return nullptr;
}

const std::uint8_t* rel_bytes(const std::vector<std::uint8_t>& rel, std::uint32_t section, std::uint32_t offset, std::uint32_t size) {
    if (rel.size() < 0x40) return nullptr;
    const std::uint32_t section_count = rd32(rel.data() + 0x0C), info_offset = rd32(rel.data() + 0x10);
    if (section >= section_count || std::uint64_t(info_offset) + 8ull * section_count > rel.size()) return nullptr;
    const std::uint8_t* s = rel.data() + info_offset + 8 * section;
    const std::uint32_t section_offset = rd32(s) & ~1u, section_length = rd32(s + 4);
    if (section_offset == 0 || std::uint64_t(offset) + size > section_length ||
        std::uint64_t(section_offset) + offset + size > rel.size())
        return nullptr;
    return rel.data() + section_offset + offset;
}

void fill_locked(State& st, void* array, std::uint32_t size, std::uint32_t id) {
    if (id >= row_count || size != rows[id].size || st.data[id].size() != size) {
        std::fprintf(stderr, "windwaker: asset array %u (%s) is %u bytes, the table says %u\n", id,
                     id < row_count ? rows[id].name : "?", size, id < row_count ? rows[id].size : 0);
        std::fflush(nullptr);
        std::abort();
    }
    std::memcpy(array, st.data[id].data(), size);
    ++st.filled;
}

}

// Called by the stub headers: during static initialization the array is recorded and filled once
// the disc is read; inside a function (first call, after the load) it is filled at once.
bool cos_asset_fill(void* array, unsigned int size, unsigned int id) {
    State& st = state();
    std::lock_guard<std::mutex> guard(st.lock);
    if (st.loaded) fill_locked(st, array, size, id);
    else st.pending.push_back({array, size, id});
    return true;
}

namespace tww::platform {

void load_assets(const std::string& gamedata) {
    State& st = state();
    std::vector<std::uint8_t> dol;
    if (!read_file(gamedata + "/sys/main.dol", dol)) disc_error("sys/main.dol cannot be read");
    st.data.resize(row_count);
    bool dol_checked = false;
    std::string current_file, current_arc;
    bool have_current = false;
    std::vector<std::uint8_t> container, rel;
    for (std::uint32_t i = 0; i < row_count; ++i) {
        const Row& r = rows[i];
        const std::uint8_t* source;
        if (r.file[0] == '\0') {
            if (!dol_checked) {
                if (starlet::disc::sha1_hex(dol.data(), dol.size()) != r.sha1) disc_error("main.dol is not GZLE01 revision 0's");
                dol_checked = true;
            }
            source = dol_bytes(dol, r.offset, r.size);
        } else {
            if (!have_current || current_file != r.file || current_arc != r.arc_file) {
                if (!have_current || current_file != r.file) {
                    const char* name = r.file[0] == '/' ? r.file + 1 : r.file;
                    if (!read_file(gamedata + "/files/" + name, container)) disc_error(std::string(r.file) + " cannot be read");
                }
                if (r.arc_file[0] != '\0') {
                    if (!rarc_find(container, r.arc_file, rel)) disc_error(std::string(r.file) + " has no " + r.arc_file);
                } else {
                    rel = container;
                }
                if (starlet::disc::sha1_hex(rel.data(), rel.size()) != r.sha1)
                    disc_error(std::string(r.file) + (r.arc_file[0] ? ":" : "") + r.arc_file + " is not GZLE01 revision 0's");
                current_file = r.file;
                current_arc = r.arc_file;
                have_current = true;
            }
            source = rel_bytes(rel, r.section, r.offset, r.size);
        }
        if (!source) disc_error(std::string(r.name) + ": no data at its address in " + (r.file[0] ? r.file : "main.dol"));
        auto& d = st.data[i];
        d.assign(source, source + r.size);
        if (r.kind == COS_ASSET_F32) {
            for (std::uint32_t k = 0; k + 4 <= r.size; k += 4) {
                const std::uint32_t v = rd32(&d[k]);
                std::memcpy(&d[k], &v, 4);
            }
        }
    }
    std::lock_guard<std::mutex> guard(st.lock);
    st.loaded = true;
    for (const Pending& p : st.pending) fill_locked(st, p.array, p.size, p.id);
    st.pending.clear();
    std::printf("Game data: %u arrays read from main.dol and the RELs, %u filled at start-up\n", row_count, st.filled);
}

}
