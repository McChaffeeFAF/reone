/* Copyright (c) 2026 The reone project contributors */

#include "reone/net/fingerprint.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "reone/net/bytes.h"
#include "reone/system/logutil.h"

namespace reone {

namespace net {

namespace {

constexpr uint64_t kPrime1 = 0x9e3779b185ebca87ull;
constexpr uint64_t kPrime2 = 0xc2b2ae3d27d4eb4full;
constexpr uint64_t kPrime3 = 0x165667b19e3779f9ull;
constexpr uint64_t kPrime4 = 0x85ebca77c2b2ae63ull;
constexpr uint64_t kPrime5 = 0x27d4eb2f165667c5ull;

constexpr char kCacheMagic[] = "reone-fingerprint-cache 1 xxh64";
constexpr char kDigestTag[] = "reone-files-v1";
constexpr uint64_t kMissingSize = ~0ull;
constexpr size_t kMaxCacheLine = 8192; // a path is far shorter; a longer line is a corrupt cache

uint64_t rotl(uint64_t x, int r) {
    return (x << r) | (x >> (64 - r));
}

uint64_t read64(const uint8_t *p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; --i) {
        v = (v << 8) | p[i];
    }
    return v;
}

uint32_t read32(const uint8_t *p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint64_t round64(uint64_t acc, uint64_t input) {
    acc += input * kPrime2;
    acc = rotl(acc, 31);
    return acc * kPrime1;
}

uint64_t mergeRound(uint64_t acc, uint64_t value) {
    acc ^= round64(0, value);
    return acc * kPrime1 + kPrime4;
}

std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return text;
}

bool cancelled(const std::atomic<bool> *cancel) {
    return cancel && cancel->load(std::memory_order_relaxed);
}

void checkCancel(const std::atomic<bool> *cancel) {
    if (cancelled(cancel)) {
        throw FingerprintCancelled();
    }
}

/**
 * Path text is UTF-8 everywhere (u8string, u8path): with MSVC, string() goes
 * through the ANSI code page and throws on a name it cannot spell, and the
 * digests would depend on the platform.
 */
std::string utf8(const std::filesystem::path &path) {
    return path.generic_u8string();
}

std::string fileName(const std::filesystem::path &path) {
    return path.filename().u8string();
}

/** The lower-cased extension without its dot ("2da"); empty for none (".DS_Store" has none). */
std::string extensionOf(const std::filesystem::path &path) {
    if (!path.has_extension()) {
        return std::string();
    }
    return lower(path.extension().u8string().substr(1));
}

/** Case-insensitive lookup of one child: installs copied from Windows vary. */
std::filesystem::path findChild(const std::filesystem::path &dir, const std::string &name) {
    std::error_code ec;
    auto direct = dir / std::filesystem::u8path(name);
    if (std::filesystem::exists(direct, ec)) {
        return direct;
    }
    if (!std::filesystem::is_directory(dir, ec)) {
        return {};
    }
    auto wanted = lower(name);
    for (auto it = std::filesystem::directory_iterator(dir, ec); !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
        if (lower(fileName(it->path())) == wanted) {
            return it->path();
        }
    }
    return {};
}

/** A relative path ("data/2da.bif") resolved one component at a time, ignoring case. */
std::filesystem::path findRelative(const std::filesystem::path &root, const std::string &relative) {
    std::filesystem::path current = root;
    size_t start = 0;
    while (start <= relative.size()) {
        auto end = relative.find('/', start);
        auto part = relative.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (!part.empty()) {
            current = findChild(current, part);
            if (current.empty()) {
                return {};
            }
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return current;
}

std::string hex(uint64_t value) {
    char buffer[17];
    std::snprintf(buffer, sizeof(buffer), "%016llx", static_cast<unsigned long long>(value));
    return buffer;
}

void hashU64(ContentHash64 &hash, uint64_t value) {
    uint8_t bytes[8];
    for (int i = 0; i < 8; ++i) {
        bytes[i] = static_cast<uint8_t>((value >> (8 * i)) & 0xff);
    }
    hash.update(bytes, sizeof(bytes));
}

void hashText(ContentHash64 &hash, const std::string &text) {
    hashU64(hash, text.size());
    hash.update(text.data(), text.size());
}

int64_t fileTime(const std::filesystem::path &path, std::error_code &ec) {
    return static_cast<int64_t>(std::filesystem::last_write_time(path, ec).time_since_epoch().count());
}

/** The text that names a game root: the cache's file name and its root line. */
std::string cacheIdentity(const std::filesystem::path &root) {
    std::error_code ec;
    auto canonical = std::filesystem::weakly_canonical(root, ec);
    return lower(utf8(ec ? root.lexically_normal() : canonical));
}

// The archives the engine finds in modules/, nwm/ and lips/ (modulediscovery.cpp).
bool isModuleArchive(const std::string &extension) {
    for (auto known : {"mod", "rim", "erf", "nwm", "rsv", "sav"}) {
        if (extension == known) {
            return true;
        }
    }
    return false;
}

// The extensions findEncapsulatedByBasename probes, in its order.
constexpr const char *kEncapsulatedProbeOrder[] {"nwm", "mod", "sav", "erf", "hak"};

bool isAudio(const std::string &extension) {
    return extension == "wav" || extension == "mp3" || extension == "ogg";
}

/** One file a category covers. */
struct FileItem {
    std::string key;      // to its game root, '/', case as found: orders names that differ only in case
    std::string relative; // the same, lower-cased: what the digest names and the cache key
    std::filesystem::path path;
    bool exists {false};
    uint64_t size {0};
    int64_t mtime {0};
    uint64_t hash {0};
    bool cached {false};
    bool collides {false}; // another file of its root has the same lower-cased name: never cached
};

struct CategoryFiles {
    FileCategory category {FileCategory::Core};
    std::vector<FileItem> files;
};

/** The files of one game root, what the scan of it covers, and the cache that goes with it. */
struct RootScan {
    std::filesystem::path root;
    std::string prefix;             // before each digest name: "" for the game, "content0/" for a content root
    std::vector<std::string> scope; // lower-cased files and "folder/" prefixes this scan covers
    std::filesystem::path cacheFile;
    FingerprintCache cache;
    std::vector<CategoryFiles> categories;

    bool inScope(const std::string &key) const {
        auto name = lower(key);
        for (const auto &covered : scope) {
            if (!covered.empty() && covered.back() == '/' ? name.rfind(covered, 0) == 0 : name == covered) {
                return true;
            }
        }
        return false;
    }
};

/** Builds a root's file lists: what it covers, under the engine's mount rules. */
class RootBuilder {
public:
    RootBuilder(RootScan &scan, const FingerprintRequest &request, const std::atomic<bool> *cancel) :
        _scan(scan), _request(request), _cancel(cancel) {
    }

    /** A required file by name: listed as missing when it is not there, so a missing one still differs. */
    void named(std::vector<FileItem> &files, const std::string &relative) {
        checkCancel(_cancel);
        _scan.scope.push_back(lower(relative));
        auto path = findRelative(_scan.root, relative);
        if (path.empty()) {
            FileItem item;
            item.key = relative;
            item.relative = lower(relative);
            files.push_back(std::move(item));
            return;
        }
        add(files, path);
    }

    /** An optional file: nothing when it is not there. */
    bool optional(std::vector<FileItem> &files, const std::string &relative) {
        checkCancel(_cancel);
        _scan.scope.push_back(lower(relative));
        auto path = findRelative(_scan.root, relative);
        std::error_code ec;
        if (!path.empty() && std::filesystem::is_regular_file(path, ec)) {
            add(files, path);
            return true;
        }
        return false;
    }

    /**
     * The files of a folder that accept() takes (it is given the file and
     * whether it sits at the folder's top level); recursive or the top level
     * only. A missing folder adds nothing (the same as an empty one).
     */
    template <class Accept>
    void folder(std::vector<FileItem> &files, const std::string &name, bool recursive, Accept accept) {
        _scan.scope.push_back(lower(name) + "/");
        auto dir = findChild(_scan.root, name);
        std::error_code ec;
        if (dir.empty() || !std::filesystem::is_directory(dir, ec)) {
            return;
        }
        auto take = [&](const std::filesystem::directory_entry &entry, bool topLevel) {
            checkCancel(_cancel);
            std::error_code fileError;
            if (entry.is_regular_file(fileError) && accept(entry.path(), topLevel)) {
                add(files, entry.path());
            }
        };
        if (recursive) {
            auto options = std::filesystem::directory_options::skip_permission_denied;
            for (auto it = std::filesystem::recursive_directory_iterator(dir, options, ec);
                 !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
                take(*it, it.depth() == 0);
            }
        } else {
            for (auto it = std::filesystem::directory_iterator(dir, ec); !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
                take(*it, true);
            }
        }
    }

    /** chitin.key and every BIF it lists. */
    void keyAndBifs(std::vector<FileItem> &files) {
        auto key = findChild(_scan.root, "chitin.key");
        named(files, "chitin.key");
        if (key.empty()) {
            return;
        }
        for (const auto &bif : keyBifNames(key, _cancel)) {
            named(files, bif);
        }
    }

    /** What a loose resource folder mounts (container/folder.cpp): a known resource extension. */
    bool resource(const std::filesystem::path &path) const {
        auto extension = extensionOf(path);
        if (extension.empty()) {
            return false;
        }
        return _request.isResourceExtension ? _request.isResourceExtension(extension) : true;
    }

private:
    RootScan &_scan;
    const FingerprintRequest &_request;
    const std::atomic<bool> *_cancel;

    void add(std::vector<FileItem> &files, const std::filesystem::path &path) {
        FileItem item;
        item.key = utf8(path.lexically_relative(_scan.root));
        item.relative = lower(item.key);
        item.path = path;
        std::error_code ec;
        if (std::filesystem::is_regular_file(path, ec)) {
            item.size = static_cast<uint64_t>(std::filesystem::file_size(path, ec));
            if (!ec) {
                item.mtime = fileTime(path, ec);
            }
            item.exists = !ec;
        }
        files.push_back(std::move(item));
    }
};

/**
 * The categories of the game's own install, under the engine's mount rules
 * (resource/director.cpp). Left out: streamsounds, streamvoice and movies,
 * and the audio of K1's streamwaves and streammusic (a different voice-over or
 * movie never changes the simulation, and they are about half an install's
 * bytes); TSL's stream folders, which it reads only as audio; the executables;
 * and our own files (reone.cfg, saves, logs, this cache) - see the header.
 */
void gameCategories(RootScan &scan, const FingerprintRequest &request, const std::atomic<bool> *cancel) {
    RootBuilder build(scan, request, cancel);
    auto archive = [](const std::filesystem::path &path, bool topLevel) { return topLevel && isModuleArchive(extensionOf(path)); };

    CategoryFiles core {FileCategory::Core, {}};
    build.keyAndBifs(core.files);
    build.optional(core.files, "patch.erf");
    // rims/ is a loose folder (any depth) and holds GLOBAL.rim and the module adjuncts.
    build.folder(core.files, "rims", true, [&](const std::filesystem::path &path, bool topLevel) {
        return build.resource(path) || archive(path, topLevel);
    });
    if (request.kotor1) {
        // K1 mounts the first players.* it finds, for the whole session.
        for (auto extension : kEncapsulatedProbeOrder) {
            if (build.optional(core.files, std::string("players.") + extension)) {
                break;
            }
        }
    }
    scan.categories.push_back(std::move(core));

    CategoryFiles modules {FileCategory::Modules, {}};
    build.folder(modules.files, "modules", false, archive);
    build.folder(modules.files, "nwm", false, archive);
    scan.categories.push_back(std::move(modules));

    CategoryFiles tlk {FileCategory::Tlk, {}};
    build.named(tlk.files, "dialog.tlk");
    scan.categories.push_back(std::move(tlk));

    CategoryFiles overrides {FileCategory::Override, {}};
    build.folder(overrides.files, "override", true, [&](const std::filesystem::path &path, bool topLevel) {
        if (build.resource(path)) {
            return true;
        }
        // K1's override texture archive (override/textures.*).
        if (!request.kotor1 || !topLevel || lower(path.stem().u8string()) != "textures") {
            return false;
        }
        auto extension = extensionOf(path);
        return std::any_of(std::begin(kEncapsulatedProbeOrder), std::end(kEncapsulatedProbeOrder),
                           [&](const char *known) { return extension == known; });
    });
    if (request.kotor1) {
        // K1 registers these as ordinary loose folders, after override: any
        // resource there outranks override's. Only the audio is left out.
        for (auto name : {"streamwaves", "streammusic"}) {
            build.folder(overrides.files, name, true, [&](const std::filesystem::path &path, bool) {
                return build.resource(path) && !isAudio(extensionOf(path));
            });
        }
    }
    scan.categories.push_back(std::move(overrides));

    CategoryFiles lips {FileCategory::Lips, {}};
    build.folder(lips.files, "lips", false, archive);
    scan.categories.push_back(std::move(lips));

    CategoryFiles packs {FileCategory::TexturePacks, {}};
    build.folder(packs.files, "texturepacks", false, [](const std::filesystem::path &path, bool) { return extensionOf(path) == "erf"; });
    scan.categories.push_back(std::move(packs));
}

/** What a TSL --root content folder adds over the game (resource/odysseyroots.cpp). */
void contentRootCategories(RootScan &scan, const FingerprintRequest &request, const std::atomic<bool> *cancel) {
    RootBuilder build(scan, request, cancel);
    auto archive = [](const std::filesystem::path &path, bool topLevel) { return topLevel && isModuleArchive(extensionOf(path)); };

    CategoryFiles modules {FileCategory::Modules, {}};
    build.folder(modules.files, "modules", false, archive);
    scan.categories.push_back(std::move(modules));

    CategoryFiles tlk {FileCategory::Tlk, {}};
    build.optional(tlk.files, "dialog.tlk"); // the last root with one replaces the game's
    scan.categories.push_back(std::move(tlk));

    CategoryFiles overrides {FileCategory::Override, {}};
    build.folder(overrides.files, "override", true, [&](const std::filesystem::path &path, bool) { return build.resource(path); });
    scan.categories.push_back(std::move(overrides));

    CategoryFiles lips {FileCategory::Lips, {}};
    build.folder(lips.files, "lips", false, archive);
    scan.categories.push_back(std::move(lips));
}

/** What mountK2DataSources mounts from the K2 install (minus streamsounds: audio). */
void k2MergeCategories(RootScan &scan, const FingerprintRequest &request, const std::atomic<bool> *cancel) {
    RootBuilder build(scan, request, cancel);
    CategoryFiles merged {FileCategory::K2Merged, {}};
    build.keyAndBifs(merged.files);
    build.optional(merged.files, "texturepacks/swpc_tex_gui.erf");
    build.optional(merged.files, "texturepacks/swpc_tex_tpa.erf");
    scan.categories.push_back(std::move(merged));
}

/**
 * One category's digest. Files sort by their lower-cased name, then the name
 * as spelled; of names that differ only in case (a case-sensitive file
 * system), the first in that order is kept, the same on every run.
 */
uint64_t categoryDigest(FileCategory category, std::vector<FileItem> &files) {
    std::sort(files.begin(), files.end(), [](const FileItem &a, const FileItem &b) {
        return a.relative != b.relative ? a.relative < b.relative : a.key < b.key;
    });
    files.erase(std::unique(files.begin(), files.end(), [](const FileItem &a, const FileItem &b) { return a.relative == b.relative; }),
                files.end());
    ContentHash64 digest;
    hashText(digest, kDigestTag);
    hashText(digest, fileCategoryName(category));
    hashU64(digest, files.size());
    for (const auto &file : files) {
        hashText(digest, file.relative);
        hashU64(digest, file.exists ? file.size : kMissingSize);
        hashU64(digest, file.exists ? file.hash : 0);
    }
    return digest.value();
}

/** A line of at most limit bytes; 1 read, 0 end of file, -1 too long. */
int readLine(std::istream &in, std::string &line, size_t limit) {
    line.clear();
    auto *buffer = in.rdbuf();
    if (!buffer) {
        return 0;
    }
    bool any = false;
    for (;;) {
        auto c = buffer->sbumpc();
        if (c == std::char_traits<char>::eof()) {
            return any ? 1 : 0;
        }
        any = true;
        if (c == '\n') {
            return 1;
        }
        if (line.size() >= limit) {
            return -1;
        }
        line.push_back(static_cast<char>(c));
    }
}

/** Removes what an interrupted save() left: <name>.cache.tmp<n> files more than a day old. */
void sweepStaleTemporaries(const std::filesystem::path &dir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) {
        return;
    }
    auto now = std::filesystem::file_time_type::clock::now();
    for (auto it = std::filesystem::directory_iterator(dir, ec); !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
        std::error_code fileError;
        if (fileName(it->path()).find(".cache.tmp") == std::string::npos || !it->is_regular_file(fileError)) {
            continue;
        }
        auto written = std::filesystem::last_write_time(it->path(), fileError);
        if (!fileError && now - written > std::chrono::hours(24)) {
            std::filesystem::remove(it->path(), fileError);
        }
    }
}

} // namespace

// Categories

const char *fileCategoryName(FileCategory category) {
    switch (category) {
    case FileCategory::Core:
        return "core";
    case FileCategory::Modules:
        return "modules";
    case FileCategory::Tlk:
        return "tlk";
    case FileCategory::Override:
        return "override";
    case FileCategory::Lips:
        return "lips";
    case FileCategory::TexturePacks:
        return "texturepacks";
    case FileCategory::K2Merged:
        return "k2merged";
    }
    return "unknown";
}

std::string fileCategoryList(uint32_t mask) {
    std::string result;
    for (int i = 0; i < kFileCategoryCount; ++i) {
        auto category = static_cast<FileCategory>(i);
        if (mask & fileCategoryBit(category)) {
            if (!result.empty()) {
                result += ",";
            }
            result += fileCategoryName(category);
        }
    }
    return result;
}

uint32_t parseFileCategoryList(const std::string &list) {
    uint32_t mask = 0;
    size_t start = 0;
    while (start <= list.size()) {
        auto end = list.find(',', start);
        auto name = list.substr(start, end == std::string::npos ? std::string::npos : end - start);
        name.erase(0, name.find_first_not_of(' '));
        name.erase(name.find_last_not_of(' ') + 1);
        for (int i = 0; i < kFileCategoryCount; ++i) {
            auto category = static_cast<FileCategory>(i);
            if (name == fileCategoryName(category)) {
                mask |= fileCategoryBit(category);
            }
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return mask;
}

uint32_t differingFileCategories(const Fingerprint &a, const Fingerprint &b) {
    if (!a.present || !b.present) {
        return kAllFileCategories; // nothing was checked: never a match
    }
    uint32_t mask = 0;
    for (int i = 0; i < kFileCategoryCount; ++i) {
        auto category = static_cast<FileCategory>(i);
        if (a.digest(category) != b.digest(category)) {
            mask |= fileCategoryBit(category);
        }
    }
    return mask;
}

std::string describeFileDifferences(uint32_t mask) {
    std::string text;
    auto add = [&](FileCategory category, const char *sentence) {
        if (mask & fileCategoryBit(category)) {
            text += (text.empty() ? "" : " ") + std::string(sentence);
        }
    };
    add(FileCategory::Core, "Your game data (chitin.key and its BIF archives, patch.erf, rims) differs from the host's (another version or patch?).");
    add(FileCategory::Modules, "Your modules folder differs from the host's (mods?).");
    add(FileCategory::Override, "Your override folder differs from the host's (mods?).");
    add(FileCategory::K2Merged, "The K2 content merged into your game differs from the host's (the K2 merge on for only one of you, or another K2 install?).");
    add(FileCategory::Tlk, "Your dialog.tlk differs from the host's (another language or a text mod?).");
    add(FileCategory::Lips, "Your lips folder differs from the host's (another language?).");
    add(FileCategory::TexturePacks, "Your texture packs differ from the host's (texture mods?).");
    return text;
}

std::string describeFingerprint(const Fingerprint &f) {
    if (!f.present) {
        return "absent";
    }
    std::string text;
    for (int i = 0; i < kFileCategoryCount; ++i) {
        auto category = static_cast<FileCategory>(i);
        text += (i ? " " : "") + std::string(fileCategoryName(category)) + "=" + hex(f.digest(category));
    }
    return text;
}

// Hashes

uint64_t hashFile(const std::filesystem::path &path) {
    if (path.empty()) {
        return 0;
    }
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return 0;
    }
    Fnv1a64 hash;
    std::vector<char> buffer(1 << 16);
    while (in) {
        in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        auto count = in.gcount();
        if (count > 0) {
            hash.update(buffer.data(), static_cast<size_t>(count));
        }
    }
    return hash.value();
}

void ContentHash64::update(const void *data, size_t size) {
    auto p = static_cast<const uint8_t *>(data);
    _total += size;
    if (_buffered > 0) {
        size_t take = std::min(size, sizeof(_buffer) - _buffered);
        std::memcpy(_buffer + _buffered, p, take);
        _buffered += take;
        p += take;
        size -= take;
        if (_buffered < sizeof(_buffer)) {
            return;
        }
        for (int i = 0; i < 4; ++i) {
            _v[i] = round64(_v[i], read64(_buffer + 8 * i));
        }
        _buffered = 0;
    }
    while (size >= 32) {
        _v[0] = round64(_v[0], read64(p));
        _v[1] = round64(_v[1], read64(p + 8));
        _v[2] = round64(_v[2], read64(p + 16));
        _v[3] = round64(_v[3], read64(p + 24));
        p += 32;
        size -= 32;
    }
    if (size > 0) {
        std::memcpy(_buffer, p, size);
        _buffered = size;
    }
}

uint64_t ContentHash64::value() const {
    uint64_t h;
    if (_total >= 32) {
        h = rotl(_v[0], 1) + rotl(_v[1], 7) + rotl(_v[2], 12) + rotl(_v[3], 18);
        for (int i = 0; i < 4; ++i) {
            h = mergeRound(h, _v[i]);
        }
    } else {
        h = kPrime5; // seed 0
    }
    h += _total;
    const uint8_t *p = _buffer;
    size_t left = _buffered;
    while (left >= 8) {
        h ^= round64(0, read64(p));
        h = rotl(h, 27) * kPrime1 + kPrime4;
        p += 8;
        left -= 8;
    }
    if (left >= 4) {
        h ^= static_cast<uint64_t>(read32(p)) * kPrime1;
        h = rotl(h, 23) * kPrime2 + kPrime3;
        p += 4;
        left -= 4;
    }
    while (left > 0) {
        h ^= static_cast<uint64_t>(*p) * kPrime5;
        h = rotl(h, 11) * kPrime1;
        ++p;
        --left;
    }
    h ^= h >> 33;
    h *= kPrime2;
    h ^= h >> 29;
    h *= kPrime3;
    h ^= h >> 32;
    return h;
}

uint64_t contentHash(const void *data, size_t size) {
    ContentHash64 hash;
    hash.update(data, size);
    return hash.value();
}

std::optional<uint64_t> fileContentHash(const std::filesystem::path &path, uint64_t expectedSize, const std::atomic<bool> *cancel,
                                        std::atomic<uint64_t> *bytesHashed) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    ContentHash64 hash;
    std::vector<char> buffer(1 << 20);
    uint64_t total = 0;
    while (in) {
        if (cancelled(cancel)) {
            return std::nullopt;
        }
        in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        auto count = in.gcount();
        if (count > 0) {
            hash.update(buffer.data(), static_cast<size_t>(count));
            total += static_cast<uint64_t>(count);
            if (bytesHashed) {
                bytesHashed->fetch_add(static_cast<uint64_t>(count), std::memory_order_relaxed);
            }
        }
    }
    if (in.bad() || total != expectedSize) {
        return std::nullopt;
    }
    return hash.value();
}

std::vector<std::string> keyBifNames(const std::filesystem::path &keyPath, const std::atomic<bool> *cancel) {
    std::vector<std::string> result;
    std::ifstream in(keyPath, std::ios::binary);
    if (!in) {
        return result;
    }
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (bytes.size() < 24 || std::memcmp(bytes.data(), "KEY ", 4) != 0) {
        return result;
    }
    uint32_t bifCount = read32(&bytes[8]);
    uint32_t tableOffset = read32(&bytes[16]);
    if (bifCount > 100000) {
        return result;
    }
    for (uint32_t i = 0; i < bifCount; ++i) {
        checkCancel(cancel);
        size_t entry = static_cast<size_t>(tableOffset) + 12u * i;
        if (entry + 12 > bytes.size()) {
            break;
        }
        uint32_t nameOffset = read32(&bytes[entry + 4]);
        uint16_t nameSize = static_cast<uint16_t>(bytes[entry + 8] | (bytes[entry + 9] << 8));
        // An empty name points anywhere, the end of the file included: never index it.
        if (nameSize == 0 || nameOffset >= bytes.size() || static_cast<size_t>(nameOffset) + nameSize > bytes.size()) {
            continue;
        }
        std::string name(reinterpret_cast<const char *>(bytes.data() + nameOffset), nameSize);
        auto nul = name.find('\0');
        if (nul != std::string::npos) {
            name.resize(nul);
        }
        std::replace(name.begin(), name.end(), '\\', '/');
        // Only names inside the game folder: no drive, no root, no "..".
        bool inside = !name.empty() && name[0] != '/' && name.find(':') == std::string::npos;
        for (size_t start = 0; inside && start <= name.size();) {
            auto end = name.find('/', start);
            if (name.compare(start, end == std::string::npos ? std::string::npos : end - start, "..") == 0) {
                inside = false;
            }
            if (end == std::string::npos) {
                break;
            }
            start = end + 1;
        }
        // BIF names are ASCII: anything else is a damaged key.
        inside = inside && std::all_of(name.begin(), name.end(), [](char c) {
                     auto u = static_cast<unsigned char>(c);
                     return u >= 0x20 && u < 0x7f;
                 });
        if (inside) {
            result.push_back(lower(name));
        }
    }
    return result;
}

// Cache

bool FingerprintCache::load(const std::filesystem::path &file, const std::filesystem::path &root) {
    _entries.clear();
    _used.clear();
    _changed = false;
    sweepStaleTemporaries(file.parent_path());
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        return false;
    }
    std::unordered_map<std::string, Entry> entries;
    std::string line;
    if (readLine(in, line, kMaxCacheLine) != 1 || line != kCacheMagic) {
        return false;
    }
    if (readLine(in, line, kMaxCacheLine) != 1 || line != "root " + cacheIdentity(root)) {
        return false;
    }
    bool ended = false;
    for (;;) {
        int got = readLine(in, line, kMaxCacheLine);
        if (got < 0) {
            return false; // too long: corrupt
        }
        if (got == 0) {
            break;
        }
        if (line.rfind("end ", 0) == 0) {
            try {
                ended = std::stoull(line.substr(4)) == entries.size();
            } catch (...) {
                ended = false;
            }
            break;
        }
        // <hash hex> <size> <mtime> <relative path, may hold spaces>
        std::istringstream fields(line);
        std::string hashText, sizeText, timeText;
        if (!(fields >> hashText >> sizeText >> timeText) || hashText.size() != 16) {
            return false;
        }
        std::string relative;
        std::getline(fields, relative);
        if (relative.size() < 2 || relative[0] != ' ') {
            return false;
        }
        relative.erase(0, 1);
        Entry entry;
        try {
            size_t used = 0;
            entry.hash = std::stoull(hashText, &used, 16);
            if (used != hashText.size()) {
                return false;
            }
            entry.size = std::stoull(sizeText, &used, 10);
            if (used != sizeText.size()) {
                return false;
            }
            entry.mtime = std::stoll(timeText, &used, 10);
            if (used != timeText.size()) {
                return false;
            }
        } catch (...) {
            return false;
        }
        entries[relative] = entry;
    }
    if (!ended) {
        return false; // truncated
    }
    _entries = std::move(entries);
    return true;
}

bool FingerprintCache::save(const std::filesystem::path &file, const std::filesystem::path &root, const Keep &keep) const {
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::vector<std::pair<std::string, Entry>> sorted(_used.begin(), _used.end());
    if (keep) {
        for (const auto &[relative, entry] : _entries) {
            if (!_used.count(relative) && keep(relative)) {
                sorted.emplace_back(relative, entry);
            }
        }
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    // A unique temporary name, then a rename: two engines on one settings
    // folder (a host and a guest) never read a half-written cache.
    std::random_device random;
    auto temp = file;
    temp += ".tmp" + std::to_string(random()) + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) {
            return false;
        }
        out << kCacheMagic << '\n';
        out << "root " << cacheIdentity(root) << '\n';
        for (const auto &[relative, entry] : sorted) {
            out << hex(entry.hash) << ' ' << entry.size << ' ' << entry.mtime << ' ' << relative << '\n';
        }
        out << "end " << sorted.size() << '\n';
        if (!out.flush()) {
            out.close();
            std::filesystem::remove(temp, ec);
            return false;
        }
    }
    std::filesystem::rename(temp, file, ec);
    if (ec) {
        std::filesystem::remove(temp, ec);
        return false;
    }
    return true;
}

std::optional<uint64_t> FingerprintCache::lookup(const std::string &relative, uint64_t size, int64_t mtime) {
    auto it = _entries.find(relative);
    if (it == _entries.end() || it->second.size != size || it->second.mtime != mtime) {
        return std::nullopt;
    }
    _used[relative] = it->second;
    return it->second.hash;
}

void FingerprintCache::store(const std::string &relative, uint64_t size, int64_t mtime, uint64_t hash) {
    if (relative.find_first_of("\r\n") != std::string::npos) {
        return; // the cache is one line per file
    }
    Entry entry {size, mtime, hash};
    _used[relative] = entry;
    _changed = true;
}

bool FingerprintCache::dirty(const Keep &keep) const {
    if (_changed) {
        return true;
    }
    for (const auto &[relative, entry] : _entries) {
        if (!_used.count(relative) && !(keep && keep(relative))) {
            return true; // save() drops it
        }
    }
    return false;
}

std::filesystem::path fingerprintCacheFile(const std::filesystem::path &settingsDir, const std::filesystem::path &gameRoot) {
    auto identity = cacheIdentity(gameRoot);
    return settingsDir / "fingerprints" / (hex(contentHash(identity.data(), identity.size())) + ".cache");
}

// Scan

namespace {

/**
 * Writes a root's cache. A finished scan keeps only the entries outside what
 * it covered (another game's scan of the same root keeps its own); a
 * cancelled one keeps everything it did not get to. A failure is logged and
 * otherwise ignored: the next scan reads those files again.
 */
void saveCache(RootScan &root, bool finished) {
    if (root.cacheFile.empty()) {
        return;
    }
    FingerprintCache::Keep keep;
    if (finished) {
        keep = [&root](const std::string &relative) { return !root.inScope(relative); };
    } else {
        keep = [](const std::string &) { return true; };
    }
    try {
        if (!root.cache.dirty(keep)) {
            return;
        }
        if (!root.cache.save(root.cacheFile, root.root, keep)) {
            warn("Co-op: could not save the game file check's cache " + utf8(root.cacheFile) +
                 "; the next check reads those files again");
        }
    } catch (const std::exception &e) {
        warn("Co-op: could not save the game file check's cache " + utf8(root.cacheFile) + ": " + e.what());
    }
}

} // namespace

Fingerprint scanInstall(const FingerprintRequest &request, FingerprintStats *stats, const std::atomic<bool> *cancel,
                        std::atomic<uint64_t> *bytesHashed, std::atomic<uint64_t> *bytesToHash) {
    auto started = std::chrono::steady_clock::now();
    if (request.gamePath.empty()) {
        return Fingerprint(); // no install (embedded and test hosts): absent, never the working folder
    }
    FingerprintStats local;
    auto &st = stats ? *stats : local;
    st = FingerprintStats();

    std::vector<RootScan> roots;
    try {
        roots.emplace_back();
        roots.back().root = request.gamePath;
        gameCategories(roots.back(), request, cancel);
        for (size_t i = 0; i < request.contentRoots.size(); ++i) {
            roots.emplace_back();
            roots.back().root = request.contentRoots[i];
            roots.back().prefix = "content" + std::to_string(i) + "/";
            contentRootCategories(roots.back(), request, cancel);
        }
        if (!request.k2MergePath.empty()) {
            roots.emplace_back();
            roots.back().root = request.k2MergePath;
            k2MergeCategories(roots.back(), request, cancel);
        }
    } catch (const FingerprintCancelled &) {
        return Fingerprint(); // nothing read yet: nothing to cache
    }

    for (auto &root : roots) {
        if (!request.settingsDir.empty()) {
            root.cacheFile = fingerprintCacheFile(request.settingsDir, root.root);
            // A missing or corrupt cache starts empty; one that cannot be read
            // at all is the same: the scan goes on without it.
            try {
                root.cache.load(root.cacheFile, root.root);
            } catch (const std::exception &e) {
                warn("Co-op: ignoring the game file check's cache " + utf8(root.cacheFile) + ": " + e.what());
                root.cache = FingerprintCache();
            }
        }
        // Names that differ only in case (a case-sensitive file system) would
        // share one cache line: those files are always read.
        std::unordered_map<std::string, int> names;
        for (auto &category : root.categories) {
            for (auto &file : category.files) {
                ++names[file.relative];
            }
        }
        for (auto &category : root.categories) {
            for (auto &file : category.files) {
                ++st.files;
                file.collides = names[file.relative] > 1;
                if (!file.exists) {
                    continue;
                }
                if (file.collides) {
                    st.bytesToHash += file.size;
                } else if (auto hash = root.cache.lookup(file.relative, file.size, file.mtime)) {
                    file.hash = *hash;
                    file.cached = true;
                    ++st.reused;
                } else {
                    st.bytesToHash += file.size;
                }
            }
        }
    }

    if (bytesToHash) {
        bytesToHash->store(st.bytesToHash);
    }
    auto stop = [&]() {
        for (auto &root : roots) {
            saveCache(root, false); // what was read so far is not read again
        }
        return Fingerprint();
    };
    for (auto &root : roots) {
        for (auto &category : root.categories) {
            for (auto &file : category.files) {
                if (!file.exists || file.cached) {
                    continue;
                }
                if (cancelled(cancel)) {
                    return stop();
                }
                auto hash = fileContentHash(file.path, file.size, cancel, bytesHashed);
                if (cancelled(cancel)) {
                    return stop();
                }
                ++st.hashed;
                st.bytesHashed += file.size;
                if (request.onFileRead) {
                    request.onFileRead(st.hashed);
                }
                if (!hash) {
                    // Unreadable, or not the size it said: counted as missing, and not cached.
                    warn("Co-op: could not read " + root.prefix + file.key + " whole for the game file check; it counts as missing");
                    ++st.unreadable;
                    file.exists = false;
                    continue;
                }
                file.hash = *hash;
                if (!file.collides) {
                    root.cache.store(file.relative, file.size, file.mtime, file.hash);
                }
            }
        }
    }

    // A category's digest covers its files from every root: the game's, then
    // each content root's under "content<n>/".
    std::map<FileCategory, std::vector<FileItem>> merged;
    for (auto &root : roots) {
        for (auto &category : root.categories) {
            auto &files = merged[category.category];
            for (auto &file : category.files) {
                file.relative = root.prefix + file.relative;
                file.key = root.prefix + file.key;
                files.push_back(std::move(file));
            }
        }
    }
    Fingerprint result;
    result.present = true;
    for (auto &[category, files] : merged) {
        result.setDigest(category, categoryDigest(category, files));
    }
    for (auto &root : roots) {
        saveCache(root, true);
    }
    st.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    return result;
}

Fingerprint fingerprintInstall(const std::filesystem::path &gamePath) {
    FingerprintRequest request;
    request.gamePath = gamePath;
    return scanInstall(request);
}

// Worker

InstallFingerprinter::InstallFingerprinter(FingerprintRequest request) :
    _request(std::move(request)) {
    _thread = std::thread([this]() { run(); });
}

InstallFingerprinter::~InstallFingerprinter() {
    _cancel = true;
    if (_thread.joinable()) {
        _thread.join();
    }
}

void InstallFingerprinter::run() {
#ifdef _WIN32
    // Low priority: a cold scan reads a few GB while the main menu runs.
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#endif
    FingerprintStats stats;
    Fingerprint result;
    std::string error;
    try {
        // The bytes to read are known once the files are counted; the scan
        // sets them before it reads anything.
        result = scanInstall(_request, &stats, &_cancel, &_bytesHashed, &_bytesToHash);
        if (!result.present) {
            error = _cancel.load() ? "the check was stopped" : (_request.gamePath.empty() ? "no game folder is set" : "the check gave no result");
        }
    } catch (const std::exception &e) {
        result = Fingerprint(); // absent: the handshake refuses it instead of crashing
        error = e.what();
    } catch (...) {
        result = Fingerprint();
        error = "an unknown error";
    }
    if (!result.present && !_cancel.load()) {
        warn("Co-op: could not check the game files in " + _request.gamePath.u8string() + ": " + error);
    }
    std::lock_guard<std::mutex> lock(_mutex);
    _result = result;
    _error = error;
    _stats = stats;
    _ready = true;
    _done.notify_all();
}

bool InstallFingerprinter::ready() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _ready;
}

bool InstallFingerprinter::waitFor(int timeoutMs) {
    std::unique_lock<std::mutex> lock(_mutex);
    return _done.wait_for(lock, std::chrono::milliseconds(timeoutMs), [this]() { return _ready; });
}

Fingerprint InstallFingerprinter::result() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _result;
}

bool InstallFingerprinter::failed() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _ready && !_result.present;
}

std::string InstallFingerprinter::error() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _error;
}

FingerprintStats InstallFingerprinter::stats() const {
    std::lock_guard<std::mutex> lock(_mutex);
    if (_ready) {
        return _stats;
    }
    FingerprintStats partial;
    partial.bytesToHash = _bytesToHash.load();
    partial.bytesHashed = _bytesHashed.load();
    return partial;
}

int InstallFingerprinter::percent() const {
    if (ready()) {
        return 100;
    }
    uint64_t total = _bytesToHash.load();
    uint64_t done = _bytesHashed.load();
    if (total == 0) {
        return 0;
    }
    return static_cast<int>(std::min<uint64_t>(99, done * 100 / total));
}

} // namespace net

} // namespace reone
