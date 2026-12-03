/* Copyright (c) 2026 The reone project contributors */

#include "reone/net/fingerprint.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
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

/** Case-insensitive lookup of one child: installs copied from Windows vary. */
std::filesystem::path findChild(const std::filesystem::path &dir, const std::string &name) {
    std::error_code ec;
    auto direct = dir / name;
    if (std::filesystem::exists(direct, ec)) {
        return direct;
    }
    if (!std::filesystem::is_directory(dir, ec)) {
        return {};
    }
    auto wanted = lower(name);
    for (auto it = std::filesystem::directory_iterator(dir, ec); !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) {
        if (lower(it->path().filename().string()) == wanted) {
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

/** One file a category covers. */
struct FileItem {
    std::string relative; // to its game root, lower-cased, '/'
    std::filesystem::path path;
    bool exists {false};
    uint64_t size {0};
    int64_t mtime {0};
    uint64_t hash {0};
    bool cached {false};
};

struct CategoryFiles {
    FileCategory category {FileCategory::Core};
    std::vector<FileItem> files;
};

/** The files of one game root and the cache that goes with it. */
struct RootScan {
    std::filesystem::path root;
    std::filesystem::path cacheFile;
    FingerprintCache cache;
    std::vector<CategoryFiles> categories;
};

std::string relativeTo(const std::filesystem::path &root, const std::filesystem::path &path) {
    return lower(path.lexically_relative(root).generic_string());
}

void addFile(std::vector<FileItem> &files, const std::filesystem::path &root, const std::filesystem::path &path) {
    FileItem item;
    item.relative = relativeTo(root, path);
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

/** A required file by name: listed as missing when it is not there, so a missing one still differs. */
void addNamed(std::vector<FileItem> &files, const std::filesystem::path &root, const std::string &relative) {
    auto path = findRelative(root, relative);
    if (path.empty()) {
        FileItem item;
        item.relative = lower(relative);
        files.push_back(std::move(item));
        return;
    }
    addFile(files, root, path);
}

/** An optional file: nothing when it is not there. */
void addOptional(std::vector<FileItem> &files, const std::filesystem::path &root, const std::string &relative) {
    auto path = findRelative(root, relative);
    std::error_code ec;
    if (!path.empty() && std::filesystem::is_regular_file(path, ec)) {
        addFile(files, root, path);
    }
}

/** Every file under a folder, at any depth; a missing folder adds nothing (the same as an empty one). */
void addTree(std::vector<FileItem> &files, const std::filesystem::path &root, const std::string &folder) {
    auto dir = findChild(root, folder);
    std::error_code ec;
    if (dir.empty() || !std::filesystem::is_directory(dir, ec)) {
        return;
    }
    auto options = std::filesystem::directory_options::skip_permission_denied;
    for (auto it = std::filesystem::recursive_directory_iterator(dir, options, ec);
         !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
        std::error_code fileError;
        if (it->is_regular_file(fileError)) {
            addFile(files, root, it->path());
        }
    }
}

/** The BIF paths chitin.key lists ("data/2da.bif"), lower-cased; empty when it does not parse. */
std::vector<std::string> keyBifs(const std::filesystem::path &keyPath) {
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
        size_t entry = static_cast<size_t>(tableOffset) + 12u * i;
        if (entry + 12 > bytes.size()) {
            break;
        }
        uint32_t nameOffset = read32(&bytes[entry + 4]);
        uint16_t nameSize = static_cast<uint16_t>(bytes[entry + 8] | (bytes[entry + 9] << 8));
        if (static_cast<size_t>(nameOffset) + nameSize > bytes.size()) {
            continue;
        }
        std::string name(reinterpret_cast<const char *>(&bytes[nameOffset]), nameSize);
        auto nul = name.find('\0');
        if (nul != std::string::npos) {
            name.resize(nul);
        }
        std::replace(name.begin(), name.end(), '\\', '/');
        if (!name.empty()) {
            result.push_back(lower(name));
        }
    }
    return result;
}

void addKeyAndBifs(std::vector<FileItem> &files, const std::filesystem::path &root) {
    auto key = findChild(root, "chitin.key");
    addNamed(files, root, "chitin.key");
    if (key.empty()) {
        return;
    }
    for (const auto &bif : keyBifs(key)) {
        addNamed(files, root, bif);
    }
}

/**
 * The categories of the game's own install. Left out: streammusic,
 * streamsounds, streamwaves, streamvoice and movies (audio and video only: a
 * different voice-over or movie never changes the simulation, and they are
 * about half an install's bytes), the executables, and our own files
 * (reone.cfg, saves, logs, this cache) - see the header.
 */
std::vector<CategoryFiles> gameCategories(const std::filesystem::path &root) {
    std::vector<CategoryFiles> result;
    CategoryFiles core {FileCategory::Core, {}};
    addKeyAndBifs(core.files, root);
    addOptional(core.files, root, "patch.erf");
    addTree(core.files, root, "rims");
    result.push_back(std::move(core));

    CategoryFiles modules {FileCategory::Modules, {}};
    addTree(modules.files, root, "modules");
    addTree(modules.files, root, "nwm");
    result.push_back(std::move(modules));

    CategoryFiles tlk {FileCategory::Tlk, {}};
    addNamed(tlk.files, root, "dialog.tlk");
    result.push_back(std::move(tlk));

    CategoryFiles overrides {FileCategory::Override, {}};
    addTree(overrides.files, root, "override");
    result.push_back(std::move(overrides));

    CategoryFiles lips {FileCategory::Lips, {}};
    addTree(lips.files, root, "lips");
    result.push_back(std::move(lips));

    CategoryFiles packs {FileCategory::TexturePacks, {}};
    addTree(packs.files, root, "texturepacks");
    result.push_back(std::move(packs));
    return result;
}

/** What mountK2DataSources mounts from the K2 install (minus streamsounds: audio). */
std::vector<CategoryFiles> k2MergeCategories(const std::filesystem::path &root) {
    CategoryFiles merged {FileCategory::K2Merged, {}};
    addKeyAndBifs(merged.files, root);
    addOptional(merged.files, root, "texturepacks/swpc_tex_gui.erf");
    addOptional(merged.files, root, "texturepacks/swpc_tex_tpa.erf");
    std::vector<CategoryFiles> result;
    result.push_back(std::move(merged));
    return result;
}

/** XXH64 of a file; nullopt when it cannot be read or the scan was cancelled. */
std::optional<uint64_t> hashFileContent(const std::filesystem::path &path, const std::atomic<bool> *cancel,
                                        std::atomic<uint64_t> *bytesHashed) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    ContentHash64 hash;
    std::vector<char> buffer(1 << 20);
    while (in) {
        if (cancel && cancel->load(std::memory_order_relaxed)) {
            return std::nullopt;
        }
        in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        auto count = in.gcount();
        if (count > 0) {
            hash.update(buffer.data(), static_cast<size_t>(count));
            if (bytesHashed) {
                bytesHashed->fetch_add(static_cast<uint64_t>(count), std::memory_order_relaxed);
            }
        }
    }
    if (in.bad()) {
        return std::nullopt;
    }
    return hash.value();
}

uint64_t categoryDigest(FileCategory category, std::vector<FileItem> &files) {
    std::sort(files.begin(), files.end(), [](const FileItem &a, const FileItem &b) { return a.relative < b.relative; });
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
    if (a.present != b.present) {
        return kAllFileCategories;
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

// Cache

bool FingerprintCache::load(const std::filesystem::path &file, const std::filesystem::path &root) {
    _entries.clear();
    _used.clear();
    _changed = false;
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        return false;
    }
    std::unordered_map<std::string, Entry> entries;
    std::string line;
    if (!std::getline(in, line) || line != kCacheMagic) {
        return false;
    }
    if (!std::getline(in, line) || line != "root " + root.generic_string()) {
        return false;
    }
    bool ended = false;
    while (std::getline(in, line)) {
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

bool FingerprintCache::save(const std::filesystem::path &file, const std::filesystem::path &root) const {
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::vector<std::pair<std::string, Entry>> sorted(_used.begin(), _used.end());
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
        out << "root " << root.generic_string() << '\n';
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
    Entry entry {size, mtime, hash};
    _used[relative] = entry;
    _changed = true;
}

bool FingerprintCache::dirty() const {
    return _changed || _used.size() != _entries.size();
}

std::filesystem::path fingerprintCacheFile(const std::filesystem::path &settingsDir, const std::filesystem::path &gameRoot) {
    std::error_code ec;
    auto canonical = std::filesystem::weakly_canonical(gameRoot, ec);
    auto identity = lower((ec ? gameRoot : canonical).generic_string());
    return settingsDir / "fingerprints" / (hex(contentHash(identity.data(), identity.size())) + ".cache");
}

// Scan

Fingerprint scanInstall(const FingerprintRequest &request, FingerprintStats *stats, const std::atomic<bool> *cancel,
                        std::atomic<uint64_t> *bytesHashed, std::atomic<uint64_t> *bytesToHash) {
    auto started = std::chrono::steady_clock::now();
    if (request.gamePath.empty()) {
        return Fingerprint(); // no install (embedded and test hosts): absent, never the working folder
    }
    std::vector<RootScan> roots;
    roots.push_back(RootScan {request.gamePath, {}, {}, gameCategories(request.gamePath)});
    if (!request.k2MergePath.empty()) {
        roots.push_back(RootScan {request.k2MergePath, {}, {}, k2MergeCategories(request.k2MergePath)});
    }

    FingerprintStats local;
    auto &st = stats ? *stats : local;
    st = FingerprintStats();
    for (auto &root : roots) {
        if (!request.settingsDir.empty()) {
            root.cacheFile = fingerprintCacheFile(request.settingsDir, root.root);
            root.cache.load(root.cacheFile, root.root); // a missing or corrupt cache starts empty
        }
        for (auto &category : root.categories) {
            for (auto &file : category.files) {
                ++st.files;
                if (!file.exists) {
                    continue;
                }
                if (auto hash = root.cache.lookup(file.relative, file.size, file.mtime)) {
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
    for (auto &root : roots) {
        for (auto &category : root.categories) {
            for (auto &file : category.files) {
                if (!file.exists || file.cached) {
                    continue;
                }
                if (cancel && cancel->load()) {
                    return Fingerprint();
                }
                auto hash = hashFileContent(file.path, cancel, bytesHashed);
                if (cancel && cancel->load()) {
                    return Fingerprint();
                }
                ++st.hashed;
                st.bytesHashed += file.size;
                if (!hash) {
                    file.exists = false; // unreadable: counted as missing, and not cached
                    continue;
                }
                file.hash = *hash;
                root.cache.store(file.relative, file.size, file.mtime, file.hash);
            }
        }
    }

    Fingerprint result;
    result.present = true;
    for (auto &root : roots) {
        for (auto &category : root.categories) {
            result.setDigest(category.category, categoryDigest(category.category, category.files));
        }
        if (!root.cacheFile.empty() && root.cache.dirty()) {
            root.cache.save(root.cacheFile, root.root);
        }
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
    try {
        // The bytes to read are known once the files are counted; the scan
        // sets them before it reads anything.
        result = scanInstall(_request, &stats, &_cancel, &_bytesHashed, &_bytesToHash);
    } catch (const std::exception &) {
        result = Fingerprint(); // absent: the handshake reports it instead of crashing
    }
    std::lock_guard<std::mutex> lock(_mutex);
    _result = result;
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
