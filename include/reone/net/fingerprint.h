/* Copyright (c) 2026 The reone project contributors */

#pragma once

#include <filesystem>
#include <string>

#include "protocol.h"

namespace reone {

namespace net {

/**
 * Fingerprint of a game install, compared in the co-op handshake.
 *
 * Both players bring their own files; nothing is ever transferred. The
 * handshake only proves the two installs hold the same content:
 *  - key: FNV-1a 64 over chitin.key (the BIF index, so every BIF entry)
 *  - modules: the sorted, lower-cased module file names with their sizes
 *  - tlk: FNV-1a 64 over dialog.tlk
 *
 * A missing file hashes as absent rather than failing, so a mismatch is
 * reported instead of the join crashing.
 */
Fingerprint fingerprintInstall(const std::filesystem::path &gamePath);

/** Hash one file's bytes; 0 when it cannot be read. */
uint64_t hashFile(const std::filesystem::path &path);

/** "key=... modules=... tlk=..." in hex, for logs and netstatus. */
std::string describeFingerprint(const Fingerprint &fingerprint);

/** Which component differs first: "key", "modules", "tlk", "presence" or "". */
std::string fingerprintDifference(const Fingerprint &a, const Fingerprint &b);

} // namespace net

} // namespace reone
