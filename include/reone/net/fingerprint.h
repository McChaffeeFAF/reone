/* Copyright (c) 2026 The reone project contributors */

#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "protocol.h"

namespace reone {

namespace net {

/**
 * Fingerprint of a game install, compared in the co-op handshake.
 *
 * Both players bring their own files; nothing is ever transferred. The
 * handshake proves the two installs hold the same content, by category, so a
 * mismatch can say what differs (FileCategory):
 *  - core: chitin.key, every BIF it lists, patch.erf and rims/
 *  - modules: modules/ and nwm/
 *  - tlk: dialog.tlk
 *  - override: override/
 *  - lips: lips/
 *  - texturepacks: texturepacks/ (every pack, not only the quality in use)
 *  - k2merged: with the K2 merge on, the K2 install's chitin.key, its BIFs and
 *    the two texture packs the merge mounts (resource/k2merge.cpp)
 *
 * Only what the engine mounts is covered, by the rules it mounts it with
 * (resource/director.cpp, container/folder.cpp, modulediscovery.cpp): loose
 * folders (override/, rims/, K1's streamwaves/ and streammusic/) count only
 * files with a known resource extension, so Thumbs.db, .DS_Store or a .bak
 * file never refuse a join; modules/, nwm/ and lips/ count only the module
 * archives at their top level (.mod, .rim, .erf, .nwm, .rsv, .sav).
 *
 * Every covered file's bytes are hashed (fileContentHash). A digest covers the
 * sorted, lower-cased paths of its category's files with their sizes and
 * content hashes, so a missing folder is the same as an empty one, and neither
 * file times nor the cache change it. A listed BIF that is missing counts as a
 * file with no content.
 *
 * Also covered: K1's players.* (core); with K1, the non-audio resources in
 * streamwaves/ and streammusic/, which K1 mounts as ordinary loose folders
 * that outrank override/ (override); with TSL, each --root content folder's
 * override/, modules/, lips/ and dialog.tlk, under those categories.
 *
 * Left out on purpose: audio and video (streamsounds, streamvoice, movies, and
 * the .wav/.mp3/.ogg files of K1's stream folders; TSL reads its stream
 * folders only as audio), which never change what the game simulates and are
 * the largest part of an install; the executables; and our own files
 * (reone.cfg, saves, logs, this cache). A missing or unreadable file is hashed
 * as absent rather than failing, so a mismatch is reported instead of the
 * join crashing; an unreadable file is logged and never cached.
 *
 * Content hashes are cached per file (FingerprintCache), so only new or
 * changed files are read again. The hash is a fast check against accidental
 * differences (mods, patches), not a guard against a peer who lies.
 */

/** Category names as the wire's reject detail and the logs spell them. */
const char *fileCategoryName(FileCategory category);

/** Comma-separated names of the categories in mask, in FileCategory order ("override,modules" style). */
std::string fileCategoryList(uint32_t mask);

/** The mask a fileCategoryList() spells; unknown names are ignored. */
uint32_t parseFileCategoryList(const std::string &list);

/**
 * Categories that must match for a guest to join: what the host's simulation
 * and the guest's own module loads read. dialog.tlk and lips/ are the game's
 * language (a French and a German player play the same modules and scripts),
 * and texture packs only change how things look: those only warn.
 */
constexpr uint32_t kRequiredFileCategories =
    fileCategoryBit(FileCategory::Core) | fileCategoryBit(FileCategory::Modules) |
    fileCategoryBit(FileCategory::Override) | fileCategoryBit(FileCategory::K2Merged);

/**
 * The categories in which two fingerprints differ: every category when either
 * is absent (an absent fingerprint never matches, not even another absent one).
 * The handshake refuses an absent side before it compares (FilesUnchecked).
 */
uint32_t differingFileCategories(const Fingerprint &a, const Fingerprint &b);

/**
 * What a player is told about differing categories, one sentence each, e.g.
 * "Your override folder differs from the host's (mods?)."
 */
std::string describeFileDifferences(uint32_t mask);

/** "core=... modules=... ..." in hex, for logs and netstatus. */
std::string describeFingerprint(const Fingerprint &fingerprint);

/** Hash one file's bytes with FNV-1a 64; 0 when it cannot be read (the build string's hash). */
uint64_t hashFile(const std::filesystem::path &path);

/**
 * XXH64 (seed 0), written from the published algorithm: a fast 64-bit hash
 * for file contents. The result does not depend on how the input is split
 * into update() calls.
 */
class ContentHash64 {
public:
    void update(const void *data, size_t size);
    uint64_t value() const;

private:
    uint64_t _v[4] {0x60ea27eeadc0b5d6ull, 0xc2b2ae3d27d4eb4full, 0, 0x61c8864e7a143579ull};
    uint8_t _buffer[32] {};
    size_t _buffered {0};
    uint64_t _total {0};
};

/** XXH64 of a byte range. */
uint64_t contentHash(const void *data, size_t size);

/**
 * XXH64 of a file read whole; nullopt when it cannot be read, when the bytes
 * read are not expectedSize (the file changed under the scan, or a short
 * read), or when cancel is set.
 */
std::optional<uint64_t> fileContentHash(const std::filesystem::path &path, uint64_t expectedSize,
                                        const std::atomic<bool> *cancel = nullptr, std::atomic<uint64_t> *bytesHashed = nullptr);

/**
 * The BIF paths a chitin.key lists ("data/2da.bif"), lower-cased with '/';
 * empty when it does not parse. Empty names and names that would leave the
 * game folder (a ".." component, a drive, a ':' or a leading '/') are skipped.
 * cancel, when set, stops it (it then throws FingerprintCancelled).
 */
std::vector<std::string> keyBifNames(const std::filesystem::path &keyPath, const std::atomic<bool> *cancel = nullptr);

/** Thrown inside a scan when it is cancelled; scanInstall() turns it into an absent result. */
struct FingerprintCancelled {};

/**
 * Per-file content hashes of one game root, keyed by the file's path relative
 * to the root (lower-cased, '/'), its size and its modification time. A file
 * whose size or time changed is read again; a file changed in place with the
 * same size and time is not (doc/coop.md: delete fingerprints/ to force a
 * full read). The cache lives in our own settings folder (next to reone.cfg),
 * one file per game root, never in the install. A cache that does not parse
 * is ignored and rebuilt.
 */
class FingerprintCache {
public:
    struct Entry {
        uint64_t size {0};
        int64_t mtime {0};
        uint64_t hash {0};
    };

    /** Which entries save() keeps when no lookup or store used them; empty: none. */
    using Keep = std::function<bool(const std::string &relative)>;

    /**
     * Reads the cache for root; false (and empty) when missing, for another
     * root, or corrupt. Removes temporary files more than a day old that an
     * interrupted save() left in the cache's folder.
     */
    bool load(const std::filesystem::path &file, const std::filesystem::path &root);

    /**
     * Writes every entry looked up or stored since load, and the unused ones
     * keep() accepts: a scan keeps the entries outside what it covered (another
     * game's scan of the same root), and drops the rest (files gone).
     */
    bool save(const std::filesystem::path &file, const std::filesystem::path &root, const Keep &keep = Keep()) const;

    std::optional<uint64_t> lookup(const std::string &relative, uint64_t size, int64_t mtime);
    void store(const std::string &relative, uint64_t size, int64_t mtime, uint64_t hash);

    /** Whether save() with keep would write something different from what load() read. */
    bool dirty(const Keep &keep = Keep()) const;

    size_t size() const { return _entries.size(); }

private:
    std::unordered_map<std::string, Entry> _entries;
    std::unordered_map<std::string, Entry> _used;
    bool _changed {false};
};

/** Where the cache for one game root lives: <settingsDir>/fingerprints/<root id>.cache. */
std::filesystem::path fingerprintCacheFile(const std::filesystem::path &settingsDir, const std::filesystem::path &gameRoot);

/** What to fingerprint. */
struct FingerprintRequest {
    std::filesystem::path gamePath;
    std::filesystem::path k2MergePath; // empty unless the K2 merge is on
    std::filesystem::path settingsDir; // where the caches go; empty: no cache
    // K1's mount layout: players.*, override/textures.* and the loose
    // streamwaves/ and streammusic/ folders (resource/director.cpp).
    bool kotor1 {false};
    // TSL's --root content folders: their override/, modules/, lips/ and
    // dialog.tlk are mounted over the game's (resource/odysseyroots.cpp).
    std::vector<std::filesystem::path> contentRoots;
    // Whether a lower-cased extension ("2da") names a resource type the
    // engine mounts from a loose folder (resource::getResTypeByExt). Called
    // on the scan's thread. Empty: any extension counts (tests and tools).
    std::function<bool(const std::string &extension)> isResourceExtension;
    // Called on the scan's thread after each file it reads, with the count so
    // far (tests stop a scan at a known point through it). May be empty.
    std::function<void(uint64_t filesRead)> onFileRead;
};

/** What a scan did, for the progress line, the log and the tests. */
struct FingerprintStats {
    uint64_t files {0};       // files covered
    uint64_t hashed {0};      // files read (not in the cache, or changed)
    uint64_t reused {0};      // files whose hash came from the cache
    uint64_t bytesToHash {0}; // bytes of the files to read
    uint64_t bytesHashed {0}; // read so far
    uint64_t unreadable {0};  // files that could not be read whole (logged, counted as missing)
    double seconds {0.0};
};

/**
 * Fingerprints one install, using and refreshing the per-root caches. cancel,
 * when set, stops the scan (the result is then absent; the hashes read so far
 * are still cached); stats, when given, is updated as the scan goes. A cache
 * that cannot be read or written is logged and ignored. Other failures throw.
 */
Fingerprint scanInstall(const FingerprintRequest &request, FingerprintStats *stats = nullptr,
                        const std::atomic<bool> *cancel = nullptr, std::atomic<uint64_t> *bytesHashed = nullptr,
                        std::atomic<uint64_t> *bytesToHash = nullptr);

/** Scans one install without a cache: tests and tools. */
Fingerprint fingerprintInstall(const std::filesystem::path &gamePath);

/**
 * The install fingerprint, computed once on a low-priority worker thread from
 * engine start, so a cold scan overlaps the main menu instead of delaying a
 * join. Hosting and joining wait for it. Destroying it stops the scan. A scan
 * that fails is logged and leaves the result absent (failed()); the next host
 * or join starts a new one.
 */
class InstallFingerprinter {
public:
    explicit InstallFingerprinter(FingerprintRequest request);
    ~InstallFingerprinter();

    InstallFingerprinter(const InstallFingerprinter &) = delete;
    InstallFingerprinter &operator=(const InstallFingerprinter &) = delete;

    bool ready() const;

    /** Waits up to timeoutMs for the result; true when it is ready. */
    bool waitFor(int timeoutMs);

    /** The result; absent until ready(). */
    Fingerprint result() const;

    /** Ready without a fingerprint: the scan failed (error() says why). */
    bool failed() const;
    std::string error() const;

    FingerprintStats stats() const;

    /** 0 to 100 of the bytes to read, once the files are counted. */
    int percent() const;

    const FingerprintRequest &request() const { return _request; }

private:
    FingerprintRequest _request;
    mutable std::mutex _mutex;
    std::condition_variable _done;
    bool _ready {false};
    Fingerprint _result;
    std::string _error;
    FingerprintStats _stats;
    std::atomic<bool> _cancel {false};
    std::atomic<uint64_t> _bytesHashed {0};
    std::atomic<uint64_t> _bytesToHash {0};
    std::thread _thread;

    void run();
};

} // namespace net

} // namespace reone
