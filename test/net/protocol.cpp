/* Copyright (c) 2026 The reone project contributors */

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <filesystem>
#include <fstream>
#include <limits>

#include <gtest/gtest.h>

#include <chrono>
#include <thread>

#include "reone/net/bytes.h"
#include "reone/net/fingerprint.h"
#include "reone/net/joincode.h"
#include "reone/net/protocol.h"
#include "reone/net/transport.h"
#include "reone/resource/typeutil.h"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#endif

using namespace reone::net;

namespace {

EntityState sampleEntity() {
    EntityState s;
    s.id = 42;
    s.type = 5;
    s.key = "5:end_sith2:end_sith02:123:456";
    s.tag = "end_sith2";
    s.resref = "end_sith02";
    s.position = {1.5f, -2.25f, 0.125f};
    s.facing = dequantizeFacing(quantizeFacing(1.0f));
    s.anim = "g8a1";
    s.animTime = 0.5f;
    s.animFlags = 3;
    s.animSpeed = 1.25f;
    s.hp = 12;
    s.maxHp = 20;
    s.dead = false;
    s.rightWeapon = "g_w_blstrpstl001";
    s.leftWeapon = "";
    s.armor = "g_a_clothes01";
    s.headgear = "g_i_mask01";
    s.open = true;
    s.locked = false;
    s.doorState = 1;
    s.doorTransition = 0;
    s.flags = kFlagVisible | kFlagSelectable;
    s.attackTarget = 7;
    s.faction = 1; // Hostile_1
    s.progress = kProgressLevelUp;
    s.queue = {{kQueueAttack, 0}, {kQueueFeat, 28}, {kQueueSpell, 70}};
    return s;
}

Snapshot sampleSnapshot() {
    Snapshot snapshot;
    snapshot.tick = 1234;
    snapshot.generation = 2;
    snapshot.baseTick = 0; // full
    snapshot.worldFields = kWorldAllMask;
    snapshot.world.screen = 4;
    snapshot.world.fadeOpacity = 0.5f;
    snapshot.world.fadeColor = {0.0f, 0.0f, 0.0f};
    snapshot.world.movie = false;
    snapshot.world.cameraType = 1;
    snapshot.world.battleMusic = true;
    snapshot.world.conversation.active = true;
    snapshot.world.conversation.dialog = "end_trask01";
    snapshot.world.conversation.entry = 3;
    snapshot.world.conversation.owner = 9;
    snapshot.world.conversation.speaker = "end_trask";
    snapshot.world.conversation.replies = {90, 92};
    snapshot.world.conversation.entryEnded = true;
    snapshot.world.conversation.placeableCamera = 22;
    snapshot.world.party = {{-1, 3}, {0, 9}};
    snapshot.world.leader = 3;
    snapshot.world.movieName = "01a";
    snapshot.world.paused = true;
    snapshot.world.pausedBy = "Guest";
    snapshot.world.areaMusic.musicDay = 12;
    snapshot.world.areaMusic.musicNight = 13;
    snapshot.world.areaMusic.musicBattle = 30;
    snapshot.world.areaMusic.musicDelay = 90000;
    snapshot.world.areaMusic.musicPlaying = true;
    snapshot.world.areaMusic.ambientDay = 7;
    snapshot.world.areaMusic.ambientNight = 8;
    snapshot.world.areaMusic.ambientDayVolume = 60;
    snapshot.world.areaMusic.ambientPlaying = true;
    snapshot.world.traps = {{77, 3, {1.0f, 2.0f, 0.5f}}, {78, 0, {-4.0f, 0.0f, 0.0f}}};
    EntityRecord full;
    full.fields = static_cast<uint16_t>(kFieldAllMask & ~kFieldRemoved);
    full.state = sampleEntity();
    snapshot.entities.push_back(full);
    EntityRecord moved;
    moved.fields = kFieldPosition;
    moved.state.id = 43;
    moved.state.position = {10.0f, 20.0f, 0.0f};
    snapshot.entities.push_back(moved);
    EntityRecord removed;
    removed.fields = kFieldRemoved;
    removed.state.id = 44;
    snapshot.entities.push_back(removed);
    return snapshot;
}

EventBatch sampleEvents() {
    EventBatch snapshot;
    snapshot.generation = 2;
    snapshot.tick = 1234;
    NetEvent vfx;
    vfx.kind = EventKind::VfxBegin;
    vfx.handle = 1;
    vfx.row = 1007;
    vfx.a = 42;
    vfx.location = {1.0f, 2.0f, 3.0f};
    vfx.facing = 0.5f;
    snapshot.events.push_back(vfx);
    NetEvent end;
    end.kind = EventKind::VfxEnd;
    end.handle = 1;
    snapshot.events.push_back(end);
    NetEvent shot;
    shot.kind = EventKind::Projectile;
    shot.a = 42;
    shot.b = 3;
    shot.flags = 2;
    snapshot.events.push_back(shot);
    return snapshot;
}

template <class T>
void expectEveryTruncationRejected(const std::vector<uint8_t> &bytes) {
    for (size_t length = 0; length < bytes.size(); ++length) {
        std::vector<uint8_t> prefix(bytes.begin(), bytes.begin() + length);
        T out;
        EXPECT_FALSE(decode(prefix, out)) << "a " << length << "-byte prefix of " << bytes.size() << " decoded";
    }
    auto longer = bytes;
    longer.push_back(0);
    T out;
    EXPECT_FALSE(decode(longer, out)) << "a trailing byte was accepted";
}

} // namespace

TEST(NetBytes, round_trips_every_width_little_endian) {
    ByteWriter w;
    w.u8(0xab);
    w.u16(0x1234);
    w.u32(0xdeadbeef);
    w.u64(0x0102030405060708ull);
    w.i16(-2);
    w.i32(-3);
    w.f32(1.5f);
    w.boolean(true);
    w.str("tag");
    EXPECT_EQ(0x34, w.bytes()[1]); // little-endian
    ByteReader r(w.bytes());
    EXPECT_EQ(0xab, r.u8());
    EXPECT_EQ(0x1234, r.u16());
    EXPECT_EQ(0xdeadbeefu, r.u32());
    EXPECT_EQ(0x0102030405060708ull, r.u64());
    EXPECT_EQ(-2, r.i16());
    EXPECT_EQ(-3, r.i32());
    EXPECT_EQ(1.5f, r.f32());
    EXPECT_TRUE(r.boolean());
    EXPECT_EQ("tag", r.str());
    EXPECT_TRUE(r.ok());
    EXPECT_TRUE(r.atEnd());
}

TEST(NetBytes, reading_past_the_end_fails_and_stays_failed) {
    ByteWriter w;
    w.u16(7);
    ByteReader r(w.bytes());
    EXPECT_EQ(0u, r.u32());
    EXPECT_FALSE(r.ok());
    EXPECT_EQ(0, r.u8());
    EXPECT_FALSE(r.ok());
}

TEST(NetBytes, rejects_long_strings_non_finite_floats_and_bad_booleans) {
    ByteWriter w;
    w.str(std::string(300, 'x'));
    ByteReader longString(w.bytes(), 256);
    longString.str();
    EXPECT_FALSE(longString.ok());

    ByteWriter nan;
    nan.f32(std::numeric_limits<float>::quiet_NaN());
    ByteReader nanReader(nan.bytes());
    nanReader.f32();
    EXPECT_FALSE(nanReader.ok());

    ByteWriter inf;
    inf.f32(std::numeric_limits<float>::infinity());
    ByteReader infReader(inf.bytes());
    infReader.f32();
    EXPECT_FALSE(infReader.ok());

    std::vector<uint8_t> two {2};
    ByteReader boolReader(two);
    boolReader.boolean();
    EXPECT_FALSE(boolReader.ok());
}

TEST(NetBytes, fnv1a_matches_the_reference_vectors) {
    Fnv1a64 empty;
    EXPECT_EQ(14695981039346656037ull, empty.value());
    Fnv1a64 a;
    a.update("a");
    EXPECT_EQ(0xaf63dc4c8601ec8cull, a.value());
}

TEST(NetProtocol, hello_round_trips) {
    Hello hello;
    hello.build = "reone-coop/p1/0123456789abcdef";
    hello.mode = "story";
    hello.playerName = "Revan";
    hello.files = {true, 1, 2, 3, 4, 5, 6, 7};
    auto bytes = encode(hello);
    Hello out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(kProtocolVersion, out.protocol);
    EXPECT_EQ(hello.build, out.build);
    EXPECT_EQ("story", out.mode);
    EXPECT_EQ("Revan", out.playerName);
    EXPECT_EQ(hello.files, out.files);
    EXPECT_EQ(7u, out.files.k2Merged);
    expectEveryTruncationRejected<Hello>(bytes);
}

TEST(NetProtocol, handshake_replies_round_trip) {
    Welcome welcome {7, 1000, 30, "story", 0x1122334455667788ull};
    Welcome welcomeOut;
    ASSERT_TRUE(decode(encode(welcome), welcomeOut));
    EXPECT_EQ(0x1122334455667788ull, welcomeOut.rejoinToken);
    EXPECT_EQ(7u, welcomeOut.clientId);
    EXPECT_EQ(1000u, welcomeOut.hostTick);
    EXPECT_EQ(30, welcomeOut.tickRate);
    EXPECT_EQ(0u, welcomeOut.filesDiffer);
    expectEveryTruncationRejected<Welcome>(encode(welcome));
    welcome.filesDiffer = fileCategoryBit(FileCategory::Tlk) | fileCategoryBit(FileCategory::Override);
    ASSERT_TRUE(decode(encode(welcome), welcomeOut));
    EXPECT_EQ(welcome.filesDiffer, welcomeOut.filesDiffer);
    welcome.filesDiffer = 1u << kFileCategoryCount; // no such category
    EXPECT_FALSE(decode(encode(welcome), welcomeOut));

    Reject reject {RejectReason::FilesMismatch, "override,k2merged"};
    Reject rejectOut;
    ASSERT_TRUE(decode(encode(reject), rejectOut));
    EXPECT_EQ(RejectReason::FilesMismatch, rejectOut.reason);
    EXPECT_EQ(reject.detail, rejectOut.detail);
    EXPECT_STREQ("files_mismatch", rejectReasonName(RejectReason::FilesMismatch));

    SlotRequest request {"end_trask"};
    SlotRequest requestOut;
    ASSERT_TRUE(decode(encode(request), requestOut));
    EXPECT_EQ("end_trask", requestOut.preferredTag);

    SlotAssign slot {SlotStatus::Assigned, 0, 9, "end_trask"};
    SlotAssign slotOut;
    ASSERT_TRUE(decode(encode(slot), slotOut));
    EXPECT_EQ(SlotStatus::Assigned, slotOut.status);
    EXPECT_EQ(9u, slotOut.creatureId);
    EXPECT_EQ("end_trask", slotOut.tag);
    expectEveryTruncationRejected<SlotAssign>(encode(slot));
}

TEST(NetProtocol, handshake_decoders_reject_invalid_values) {
    Reject reject {RejectReason::Declined, ""};
    auto bytes = encode(reject);
    bytes[1] = 0;
    Reject rejectOut;
    EXPECT_FALSE(decode(bytes, rejectOut));
    bytes[1] = 200;
    EXPECT_FALSE(decode(bytes, rejectOut));

    // An assignment must name a creature.
    SlotAssign slot {SlotStatus::Assigned, 0, 0, "end_trask"};
    SlotAssign slotOut;
    EXPECT_FALSE(decode(encode(slot), slotOut));

    Welcome welcome {1, 0, 0, "story"};
    Welcome welcomeOut;
    EXPECT_FALSE(decode(encode(welcome), welcomeOut));

    // The wrong message type in the first byte.
    Hello hello;
    auto helloBytes = encode(hello);
    Welcome wrong;
    EXPECT_FALSE(decode(helloBytes, wrong));
}

TEST(NetProtocol, module_info_accepts_only_resref_names) {
    ModuleInfo info;
    info.generation = 3;
    info.module = "end_m01aa";
    info.player = {5, 91, 0, "Harness"};
    ModuleInfo out;
    ASSERT_TRUE(decode(encode(info), out));
    EXPECT_EQ(3u, out.generation);
    EXPECT_EQ("end_m01aa", out.module);
    EXPECT_EQ(5u, out.player.hostId);
    EXPECT_EQ(91, out.player.appearance);
    EXPECT_EQ("Harness", out.player.name);
    expectEveryTruncationRejected<ModuleInfo>(encode(info));

    for (auto bad : {"", "../../boot", "end m01aa", "a_very_long_module_name", "c:\\x"}) {
        info.module = bad;
        EXPECT_FALSE(decode(encode(info), out)) << bad;
    }
    info.module = "end_m01aa";
    info.player.appearance = -1;
    EXPECT_FALSE(decode(encode(info), out));
}

TEST(NetProtocol, snapshot_round_trips_every_field) {
    auto snapshot = sampleSnapshot();
    auto bytes = encode(snapshot);
    Snapshot out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(1234u, out.tick);
    EXPECT_EQ(2u, out.generation);
    EXPECT_TRUE(out.full());
    EXPECT_EQ(kWorldAllMask, out.worldFields);
    EXPECT_EQ(4, out.world.screen);
    EXPECT_EQ(0.5f, out.world.fadeOpacity);
    EXPECT_EQ(snapshot.world.conversation, out.world.conversation);
    EXPECT_EQ(snapshot.world.party, out.world.party);
    EXPECT_EQ(3u, out.world.leader);
    EXPECT_TRUE(out.world.battleMusic);
    EXPECT_EQ("01a", out.world.movieName);
    EXPECT_TRUE(out.world.paused);
    EXPECT_EQ("Guest", out.world.pausedBy);
    EXPECT_EQ(snapshot.world.areaMusic, out.world.areaMusic);
    EXPECT_EQ(snapshot.world.traps, out.world.traps);

    ASSERT_EQ(3u, out.entities.size());
    const auto &a = out.entities[0].state;
    auto b = sampleEntity();
    EXPECT_EQ(0, diffEntity(b, a));
    EXPECT_EQ(b.key, a.key);
    EXPECT_EQ(b.animTime, a.animTime);
    EXPECT_EQ(b.animSpeed, a.animSpeed);
    EXPECT_EQ(b.armor, a.armor);
    EXPECT_EQ(b.headgear, a.headgear);
    EXPECT_EQ(b.faction, a.faction);
    EXPECT_EQ(b.progress, a.progress);
    EXPECT_EQ(b.queue, a.queue);
    EXPECT_EQ(kFieldPosition, out.entities[1].fields);
    EXPECT_EQ(10.0f, out.entities[1].state.position.x);
    EXPECT_EQ(kFieldRemoved, out.entities[2].fields);
    EXPECT_EQ(44u, out.entities[2].state.id);

    // N3: a delta names its base, an earlier tick of the same visit.
    snapshot.baseTick = 1200;
    ASSERT_TRUE(decode(encode(snapshot), out));
    EXPECT_EQ(1200u, out.baseTick);
    EXPECT_FALSE(out.full());
    snapshot.baseTick = 1234;
    EXPECT_FALSE(decode(encode(snapshot), out)) << "a base must be older than the snapshot";
    snapshot.baseTick = 0;
    snapshot.tick = 0;
    EXPECT_FALSE(decode(encode(snapshot), out));
}

TEST(NetProtocol, events_travel_on_their_own_and_are_checked) {
    auto batch = sampleEvents();
    auto bytes = encode(batch);
    EventBatch out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(2u, out.generation);
    EXPECT_EQ(1234u, out.tick);
    ASSERT_EQ(3u, out.events.size());
    EXPECT_EQ(EventKind::VfxBegin, out.events[0].kind);
    EXPECT_EQ(1007u, out.events[0].row);
    EXPECT_EQ(42u, out.events[0].a);
    EXPECT_EQ(EventKind::VfxEnd, out.events[1].kind);
    EXPECT_EQ(EventKind::Projectile, out.events[2].kind);
    EXPECT_EQ(2, out.events[2].flags);
    expectEveryTruncationRejected<EventBatch>(bytes);
    batch.events[2].flags = 7;
    EXPECT_FALSE(decode(encode(batch), out));
}

TEST(NetProtocol, a_vfx_begin_carries_its_beam_source_and_body_node) {
    // eval/spec/v14_programmed_effects.md, section 6: guests draw beams.
    EventBatch batch;
    batch.generation = 1;
    batch.tick = 5;
    NetEvent beam;
    beam.kind = EventKind::VfxBegin;
    beam.handle = 9;
    beam.row = 2038;
    beam.a = 42;
    beam.b = 77;
    beam.flags = 4; // BodyNode::HandRight
    batch.events.push_back(beam);
    auto bytes = encode(batch);
    EventBatch out;
    ASSERT_TRUE(decode(bytes, out));
    ASSERT_EQ(1u, out.events.size());
    EXPECT_EQ(2038u, out.events[0].row);
    EXPECT_EQ(42u, out.events[0].a);
    EXPECT_EQ(77u, out.events[0].b);
    EXPECT_EQ(4, out.events[0].flags);
    expectEveryTruncationRejected<EventBatch>(bytes);
    batch.events[0].flags = kMaxVfxBodyNode + 1;
    EXPECT_FALSE(decode(encode(batch), out)) << "no such body node";
    EXPECT_GE(kProtocolVersion, 4) << "older peers would misread the event";
}

TEST(NetProtocol, snapshot_acks_are_small_and_checked) {
    SnapshotAck ack {3, 99};
    auto bytes = encode(ack);
    EXPECT_EQ(9u, bytes.size());
    SnapshotAck out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(3u, out.generation);
    EXPECT_EQ(99u, out.tick);
    expectEveryTruncationRejected<SnapshotAck>(bytes);
    SnapshotAck zero {3, 0};
    EXPECT_FALSE(decode(encode(zero), out));
    EXPECT_TRUE(isClientMessage(MessageType::SnapshotAck));
    EXPECT_TRUE(isHostMessage(MessageType::Events));
}

TEST(NetProtocol, a_combat_queue_change_is_its_own_field) {
    auto a = sampleEntity();
    auto b = a;
    b.queue.push_back({kQueueFeat, 29});
    EXPECT_EQ(kFieldQueue, exactDiffEntity(a, b));
    EXPECT_EQ(kFieldQueue, diffEntity(a, b));
    auto merged = a;
    mergeEntity(merged, b, kFieldQueue);
    EXPECT_EQ(b.queue, merged.queue);
    b.queue.clear(); // the fight ended
    EXPECT_EQ(kFieldQueue, exactDiffEntity(a, b));
    EXPECT_LE(kFieldQueue, kFieldAllMask) << "the field is inside the mask the reader accepts";
}

TEST(NetProtocol, exact_diffs_see_every_change_and_restarts) {
    auto a = sampleEntity();
    auto b = a;
    EXPECT_EQ(0, exactDiffEntity(a, b));
    b.position.x += 0.0001f; // below the replication tolerance, but a change
    EXPECT_EQ(kFieldPosition, exactDiffEntity(a, b));
    EXPECT_EQ(0, diffEntity(a, b));
    b = a;
    b.animSerial = a.animSerial + 1; // the same clip started again
    EXPECT_EQ(kFieldAnim, exactDiffEntity(a, b));
    b = a;
    b.animSentTick = 77; // host bookkeeping only
    EXPECT_EQ(0, exactDiffEntity(a, b));

    WorldState w;
    WorldState v = w;
    EXPECT_EQ(0, exactDiffWorld(w, v));
    v.fadeOpacity = 0.001f;
    v.pausedBy = "Guest";
    EXPECT_EQ(kWorldFade | kWorldPause, exactDiffWorld(w, v));
    mergeWorld(w, v, kWorldPause);
    EXPECT_EQ("Guest", w.pausedBy);
    EXPECT_EQ(0.0f, w.fadeOpacity);

    // Battle music on/off (17).
    v = w;
    v.battleMusic = true;
    EXPECT_EQ(kWorldBattleMusic, exactDiffWorld(w, v));
    mergeWorld(w, v, kWorldBattleMusic);
    EXPECT_TRUE(w.battleMusic);

    // The area's music and ambient tracks, and the traps the party sees (17).
    v = w;
    v.areaMusic.musicBattle = 31;
    v.traps.push_back({5, 2, {1.0f, 1.0f, 0.0f}});
    EXPECT_EQ(kWorldAreaMusic | kWorldTraps, exactDiffWorld(w, v));
    mergeWorld(w, v, kWorldAreaMusic);
    EXPECT_EQ(31, w.areaMusic.musicBattle);
    EXPECT_TRUE(w.traps.empty());
    mergeWorld(w, v, kWorldTraps);
    EXPECT_EQ(v.traps, w.traps);
}

TEST(NetProtocol, world_area_music_and_traps_refuse_bad_values) {
    Snapshot snapshot;
    snapshot.tick = 5;
    snapshot.worldFields = kWorldAreaMusic | kWorldTraps;
    snapshot.world.areaMusic.ambientDayVolume = 101;
    Snapshot out;
    EXPECT_FALSE(decode(encode(snapshot), out)) << "ambient volume above 100";
    snapshot.world.areaMusic.ambientDayVolume = 100;
    snapshot.world.traps = {{1, -1, {0.0f, 0.0f, 0.0f}}};
    EXPECT_FALSE(decode(encode(snapshot), out)) << "negative trap type";
    snapshot.world.traps[0].trapType = 4;
    ASSERT_TRUE(decode(encode(snapshot), out));
    EXPECT_EQ(snapshot.world.traps, out.world.traps);
    // Over the cap: the writer sends the first kMaxTrapMarkers.
    snapshot.world.traps.assign(kMaxTrapMarkers + 3, TrapMarker {2, 1, {0.0f, 0.0f, 0.0f}});
    ASSERT_TRUE(decode(encode(snapshot), out));
    EXPECT_EQ(kMaxTrapMarkers, out.world.traps.size());
}

TEST(NetJoinCode, codes_ignore_case_and_one_dash_and_refuse_look_alikes) {
    EXPECT_EQ("K7QM4TXR", normalizeJoinCode("k7qm-4txr"));
    EXPECT_EQ("K7QM4TXR", normalizeJoinCode(" K7QM4TXR  "));
    EXPECT_EQ("K7QM-4TXR", displayJoinCode("K7QM4TXR"));
    EXPECT_EQ("", normalizeJoinCode("K7QM-4TX"));  // seven characters
    EXPECT_EQ("", normalizeJoinCode("K7QM-4TXO")); // O is not in the alphabet
    EXPECT_EQ("", normalizeJoinCode("K7QM-4TX1"));
    EXPECT_EQ("", normalizeJoinCode("K7Q-M4-TXR")); // two dashes
    EXPECT_EQ("", normalizeJoinCode("127.0.0.1:27015"));
    for (char c : std::string("01OIL")) {
        EXPECT_EQ(nullptr, std::strchr(kJoinCodeAlphabet, c)) << c;
    }
    EXPECT_TRUE(looksLikeAddress("127.0.0.1:27015"));
    EXPECT_TRUE(looksLikeAddress("host.example:1"));
    EXPECT_FALSE(looksLikeAddress("K7QM-4TXR"));
    EXPECT_FALSE(looksLikeAddress("host:"));
}

TEST(NetJoinCode, peer_invites_carry_numeric_addresses_without_a_service) {
    EXPECT_EQ("192.168.1.8:27015", peerInviteAddress("P2P-192.168.1.8:27015"));
    EXPECT_EQ("100.77.158.113:27015", peerInviteAddress("p2P-100.77.158.113:27015"));
    EXPECT_EQ("[2001:db8::12]:27015", peerInviteAddress("P2P-[2001:DB8::12]:27015"));
    EXPECT_TRUE(peerInviteAddress("P2P-example.org:27015").empty());
    EXPECT_TRUE(peerInviteAddress("P2P-tcp://127.0.0.1:27015").empty());
    EXPECT_TRUE(peerInviteAddress("P2P-127.0.0.1:65536").empty());
    EXPECT_TRUE(peerInviteAddress("P2P-127.0.0.1:0").empty());
    EXPECT_TRUE(peerInviteAddress("P2P-2001:DB8::12:27015").empty());
    EXPECT_TRUE(peerInviteAddress("K7QM-4TXR").empty());
}

TEST(NetJoinCode, peer_invite_input_boundaries_and_canonical_ipv6) {
    for (auto invalid : {"P2P-", "P2P-[]:1", "P2P-[1.2.3.4]:27015", "P2P-[::1]", "P2P-1.2.3.4:27015/", "P2P-1.2.3.4: 27015"}) {
        EXPECT_TRUE(peerInviteAddress(invalid).empty()) << invalid;
    }
    EXPECT_TRUE(peerInviteAddress("P2P-" + std::string(1000, '1') + ":27015").empty());
    EXPECT_EQ("192.168.1.8:27015", peerInviteAddress("  P2P-192.168.1.8:27015 \n"));
    EXPECT_EQ(peerInviteAddress("P2P-[2001:DB8::12]:27015"), peerInviteAddress("p2p-[2001:db8:0:0:0:0:0:12]:27015"));
    EXPECT_EQ("P2PABCDF", normalizeJoinCode("P2P-ABCDF"));
}

TEST(NetJoinCode, extracts_chat_invites_without_combining_words) {
    EXPECT_EQ("P2P-1.2.3.4:27015", sanitizeJoinEntry("join me: P2P-1.2.3.4:27015 thanks!"));
    EXPECT_EQ("P2P-[2001:db8::1]:27015", sanitizeJoinEntry("join me: p2p-[2001:DB8::1]:27015\n"));
    EXPECT_EQ("K7QM-4TXR", sanitizeJoinEntry("  k7qm-4txr  "));
    EXPECT_EQ("P2P-", sanitizeJoinEntry("p2p-"));
    EXPECT_EQ("P2P-ABCDF", sanitizeJoinEntry("p2p-abcdf"));
    EXPECT_TRUE(sanitizeJoinEntry(std::string(1000, 'A')).empty());
    EXPECT_TRUE(normalizeJoinCode(sanitizeJoinEntry("K7QM 4TXR")).empty());
}

TEST(NetJoinCode, selects_ipv4_gateway_before_virtual_or_ipv6_adapters) {
    std::vector<PeerInviteCandidate> candidates {
        {"172.20.0.1", false, 1, true},
        {"192.168.56.1", false, 1, true},
        {"2001:db8::1", true, 1},
        {"2001::1", true, 1},
        {"2002::1", true, 1},
        {"192.168.1.20", false, 1},
        {"192.168.1.10", true, 25},
        {"10.10.0.1", true, 1, true},
        {"100.77.1.2", false, 1, true, true}};
    auto invites = selectPeerInvites(candidates, 27015);
    EXPECT_EQ("P2P-192.168.1.10:27015", invites.direct);
    EXPECT_EQ("P2P-100.77.1.2:27015", invites.tailscale);
    std::reverse(candidates.begin(), candidates.end());
    EXPECT_EQ(invites.direct, selectPeerInvites(candidates, 27015).direct);
    candidates.push_back({"192.168.2.10", true, 10});
    EXPECT_EQ("P2P-192.168.2.10:27015", selectPeerInvites(candidates, 27015).direct);
    EXPECT_TRUE(selectPeerInvites({{"2001:db8::1", true}, {"127.0.0.1"}, {"169.254.1.2"}, {"224.0.0.1"}}, 27015).direct.empty());
    EXPECT_EQ("P2P-192.168.1.20:27015", selectPeerInvites({{"192.168.1.20"}}, 27015).direct);
}

TEST(NetJoinCode, service_addresses_and_base64) {
    std::string host;
    uint16_t port = 0;
    ASSERT_TRUE(parseServiceAddress("coop.example.org", host, port));
    EXPECT_EQ("coop.example.org", host);
    EXPECT_EQ(kDefaultServicePort, port);
    ASSERT_TRUE(parseServiceAddress("kc://10.0.0.5:27300/", host, port));
    EXPECT_EQ("10.0.0.5", host);
    EXPECT_EQ(27300, port);
    ASSERT_TRUE(parseServiceAddress("tcp://[::1]:9", host, port));
    EXPECT_EQ("::1", host);
    EXPECT_FALSE(parseServiceAddress("", host, port));
    EXPECT_FALSE(parseServiceAddress("host:0", host, port));
    EXPECT_FALSE(parseServiceAddress("host:99999", host, port));
    EXPECT_FALSE(parseServiceAddress("bad host", host, port));

    const uint8_t data[] {0, 1, 2, 250, 251, 252, 253};
    for (size_t n = 0; n <= sizeof(data); ++n) {
        auto text = base64Encode(data, n);
        std::vector<uint8_t> back;
        ASSERT_TRUE(base64Decode(text, back)) << text;
        EXPECT_EQ(std::vector<uint8_t>(data, data + n), back);
    }
    EXPECT_EQ("aGk=", base64Encode(reinterpret_cast<const uint8_t *>("hi"), 2));
    std::vector<uint8_t> out;
    EXPECT_FALSE(base64Decode("aGk", out));
    EXPECT_FALSE(base64Decode("a=Gk", out));
    EXPECT_FALSE(base64Decode("aG!k", out));
    EXPECT_FALSE(base64Decode("aGk=aGk=", out));
}

TEST(NetProtocol, snapshot_rejects_every_truncation_and_trailing_byte) {
    expectEveryTruncationRejected<Snapshot>(encode(sampleSnapshot()));
}

TEST(NetProtocol, snapshot_rejects_invalid_fields) {
    auto snapshot = sampleSnapshot();
    Snapshot out;

    auto zeroId = snapshot;
    zeroId.entities[1].state.id = 0;
    EXPECT_FALSE(decode(encode(zeroId), out));

    auto unknownField = snapshot;
    unknownField.entities[1].fields = 0x8000;
    EXPECT_FALSE(decode(encode(unknownField), out));

    auto badDoor = snapshot;
    badDoor.entities[0].state.doorState = 9;
    EXPECT_FALSE(decode(encode(badDoor), out));

    auto badFaction = snapshot;
    badFaction.entities[0].state.faction = static_cast<uint8_t>(kMaxFactions);
    EXPECT_FALSE(decode(encode(badFaction), out));
    auto noFaction = snapshot;
    noFaction.entities[0].state.faction = kNoFaction;
    EXPECT_TRUE(decode(encode(noFaction), out));
    EXPECT_EQ(kNoFaction, out.entities[0].state.faction);

    auto badFade = snapshot;
    badFade.world.fadeOpacity = 2.0f;
    EXPECT_FALSE(decode(encode(badFade), out));

    auto nanPosition = snapshot;
    nanPosition.entities[1].state.position.x = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(decode(encode(nanPosition), out));

    auto tooManyReplies = snapshot;
    tooManyReplies.world.conversation.replies.assign(kMaxReplies + 1, 1);
    EXPECT_FALSE(decode(encode(tooManyReplies), out));
}

TEST(NetProtocol, snapshot_carries_every_door_transition_including_the_second_side) {
    // Upstream's two-sided doors (#357) gave a door four transitions; the
    // reader stopped at 2, so a door swinging shut (sent as 3) or open to its
    // second side dropped every snapshot that carried it.
    auto snapshot = sampleSnapshot();
    Snapshot out;
    for (uint8_t transition : {kDoorStill, kDoorOpening1, kDoorClosing, kDoorOpening2}) {
        for (uint8_t state = 0; state <= kMaxDoorState; ++state) {
            auto door = snapshot;
            door.entities[0].state.doorState = state;
            door.entities[0].state.doorTransition = transition;
            ASSERT_TRUE(decode(encode(door), out)) << int(state) << "/" << int(transition) << ": " << lastSnapshotDecodeError();
            EXPECT_EQ(state, out.entities[0].state.doorState);
            EXPECT_EQ(transition, out.entities[0].state.doorTransition);
            EXPECT_EQ("", lastSnapshotDecodeError());
        }
    }
    auto bad = snapshot;
    bad.entities[0].state.doorTransition = kMaxDoorTransition + 1;
    EXPECT_FALSE(decode(encode(bad), out));
}

TEST(NetProtocol, a_failed_snapshot_decode_names_the_entity_and_field) {
    auto snapshot = sampleSnapshot();
    Snapshot out;
    auto id = std::to_string(snapshot.entities[0].state.id);

    auto badDoor = snapshot;
    badDoor.entities[0].state.doorTransition = kMaxDoorTransition + 1;
    ASSERT_FALSE(decode(encode(badDoor), out));
    EXPECT_NE(std::string::npos, lastSnapshotDecodeError().find("entity " + id + " door: door state out of range"))
        << lastSnapshotDecodeError();

    auto longAnim = snapshot;
    longAnim.entities[0].state.anim = std::string(kMaxStringBytes + 1, 'a');
    ASSERT_FALSE(decode(encode(longAnim), out));
    EXPECT_NE(std::string::npos, lastSnapshotDecodeError().find("entity " + id + " anim: string over the length limit"))
        << lastSnapshotDecodeError();
    EXPECT_NE(std::string::npos, lastSnapshotDecodeError().find("(length 129)")) << lastSnapshotDecodeError();

    auto nanFade = snapshot;
    nanFade.world.fadeOpacity = std::numeric_limits<float>::quiet_NaN();
    ASSERT_FALSE(decode(encode(nanFade), out));
    EXPECT_NE(std::string::npos, lastSnapshotDecodeError().find("world fade: non-finite float")) << lastSnapshotDecodeError();

    auto replies = snapshot;
    replies.world.conversation.replies.assign(kMaxReplies + 1, 1);
    ASSERT_FALSE(decode(encode(replies), out));
    EXPECT_NE(std::string::npos, lastSnapshotDecodeError().find("world conversation: too many replies")) << lastSnapshotDecodeError();

    auto bytes = encode(snapshot);
    bytes.push_back(0);
    ASSERT_FALSE(decode(bytes, out));
    EXPECT_NE(std::string::npos, lastSnapshotDecodeError().find("left over")) << lastSnapshotDecodeError();

    ASSERT_TRUE(decode(encode(snapshot), out));
    EXPECT_EQ("", lastSnapshotDecodeError()) << "a success clears the reason";
}

TEST(NetProtocol, command_round_trips_and_is_bounded) {
    Command command;
    command.seq = 17;
    command.type = CommandType::UseItem;
    command.actor = 9;
    command.target = 42;
    command.point = {1.0f, 2.0f, 3.0f};
    command.run = false;
    command.param = 5;
    command.item = "g_i_medeqpmnt01";
    auto bytes = encode(command);
    Command out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(17u, out.seq);
    EXPECT_EQ(CommandType::UseItem, out.type);
    EXPECT_EQ(9u, out.actor);
    EXPECT_EQ(42u, out.target);
    EXPECT_EQ(command.point, out.point);
    EXPECT_FALSE(out.run);
    EXPECT_EQ(5, out.param);
    EXPECT_EQ("g_i_medeqpmnt01", out.item);
    expectEveryTruncationRejected<Command>(bytes);

    for (uint8_t type : {0, 40, 255}) {
        auto bad = bytes;
        bad[5] = type; // type byte follows the u32 sequence number
        EXPECT_FALSE(decode(bad, out)) << int(type);
    }
    command.point.x = 1e9f;
    EXPECT_FALSE(decode(encode(command), out));
    command.point.x = 1.0f;
    command.item = std::string(100, 'i');
    EXPECT_FALSE(decode(encode(command), out));

    std::vector<uint8_t> oversized(kMaxClientMessageBytes + 1, 0);
    oversized[0] = static_cast<uint8_t>(MessageType::Command);
    EXPECT_FALSE(decode(oversized, out));
}

TEST(NetProtocol, command_result_must_be_consistent) {
    CommandResult ok {3, true, CommandReject::None, 100};
    CommandResult out;
    ASSERT_TRUE(decode(encode(ok), out));
    EXPECT_TRUE(out.accepted);
    CommandResult rejected {4, false, CommandReject::TargetTooFar, 101};
    ASSERT_TRUE(decode(encode(rejected), out));
    EXPECT_EQ(CommandReject::TargetTooFar, out.reason);
    CommandResult contradictory {5, true, CommandReject::Busy, 0};
    EXPECT_FALSE(decode(encode(contradictory), out));
    CommandResult unknownReason {6, false, static_cast<CommandReject>(99), 0};
    EXPECT_FALSE(decode(encode(unknownReason), out));
}

TEST(NetProtocol, message_directions_partition_the_types) {
    for (uint8_t value = 1; value <= 15; ++value) {
        auto type = static_cast<MessageType>(value);
        if (type == MessageType::Bye) {
            EXPECT_TRUE(isClientMessage(type) && isHostMessage(type));
            continue;
        }
        EXPECT_NE(isClientMessage(type), isHostMessage(type)) << messageTypeName(type);
    }
    EXPECT_FALSE(peekType({}).has_value());
    EXPECT_FALSE(peekType({0}).has_value());
    EXPECT_FALSE(peekType({16}).has_value());
    EXPECT_EQ(MessageType::Snapshot, *peekType({7}));
}

TEST(NetProtocol, n2_session_commands_round_trip) {
    for (auto type : {CommandType::Ready, CommandType::Pause, CommandType::TakeItem, CommandType::CloseContainer,
                      CommandType::PickSlot}) {
        Command command;
        command.seq = 1;
        command.type = type;
        command.target = 77;
        command.param = 1;
        command.item = "end_trask";
        Command out;
        ASSERT_TRUE(decode(encode(command), out)) << commandTypeName(type);
        EXPECT_EQ(type, out.type);
        EXPECT_EQ(77u, out.target);
    }
    CommandResult refused {9, false, CommandReject::HostLeadsConversation, 5};
    CommandResult out;
    ASSERT_TRUE(decode(encode(refused), out));
    EXPECT_STREQ("host_leads_conversation", commandRejectName(out.reason));
    CommandResult last {9, false, CommandReject::ContainerNotOpen, 5};
    EXPECT_TRUE(decode(encode(last), out));
}

TEST(NetProtocol, notice_round_trips_and_rejects_control_characters) {
    Notice notice {NoticeKind::Refusal, "The host leads conversations"};
    auto bytes = encode(notice);
    Notice out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(NoticeKind::Refusal, out.kind);
    EXPECT_EQ(notice.text, out.text);
    expectEveryTruncationRejected<Notice>(bytes);
    notice.text = "bad\nline";
    EXPECT_FALSE(decode(encode(notice), out));
    bytes[1] = 9;
    EXPECT_FALSE(decode(bytes, out));
}

TEST(NetProtocol, container_view_round_trips_and_is_bounded) {
    ContainerView view;
    view.container = 55;
    view.items.push_back({101, "g_w_blstrpstl001", "G_W_BLSTRPSTL001", 1});
    view.items.push_back({102, "g_i_medeqpmnt01", "G_I_MEDEQPMNT01", 3});
    auto bytes = encode(view);
    ContainerView out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(55u, out.container);
    EXPECT_TRUE(out.open);
    ASSERT_EQ(2u, out.items.size());
    EXPECT_EQ(102u, out.items[1].id);
    EXPECT_EQ(3, out.items[1].stack);
    expectEveryTruncationRejected<ContainerView>(bytes);

    auto badRef = view;
    badRef.items[0].resref = "../x";
    EXPECT_FALSE(decode(encode(badRef), out));
    auto zeroStack = view;
    zeroStack.items[0].stack = 0;
    EXPECT_FALSE(decode(encode(zeroStack), out));
    auto zeroId = view;
    zeroId.items[1].id = 0;
    EXPECT_FALSE(decode(encode(zeroId), out));
    auto tooMany = view;
    tooMany.items.assign(kMaxContainerItems + 1, view.items[0]);
    EXPECT_FALSE(decode(encode(tooMany), out));
    ContainerView closed;
    closed.container = 55;
    closed.open = false;
    ASSERT_TRUE(decode(encode(closed), out));
    EXPECT_FALSE(out.open);
}

TEST(NetProtocol, ready_check_round_trips_and_is_bounded) {
    ReadyCheck check;
    check.id = 3;
    check.state = ReadyState::Active;
    check.initiator = "Host";
    check.destination = "end_m01ab";
    check.secondsLeft = 27;
    check.players.push_back({"Host", ReadyAnswer::Ready, false});
    check.players.push_back({"Guest", ReadyAnswer::Pending, true});
    auto bytes = encode(check);
    ReadyCheck out;
    ASSERT_TRUE(decode(bytes, out));
    EXPECT_EQ(ReadyState::Active, out.state);
    EXPECT_EQ("end_m01ab", out.destination);
    EXPECT_EQ(27, out.secondsLeft);
    ASSERT_EQ(2u, out.players.size());
    EXPECT_EQ(ReadyAnswer::Pending, out.players[1].answer);
    EXPECT_TRUE(out.players[1].busy);
    expectEveryTruncationRejected<ReadyCheck>(bytes);
    auto badState = check;
    badState.state = static_cast<ReadyState>(7);
    EXPECT_FALSE(decode(encode(badState), out));
    auto badAnswer = check;
    badAnswer.players[0].answer = static_cast<ReadyAnswer>(5);
    EXPECT_FALSE(decode(encode(badAnswer), out));
    auto crowd = check;
    crowd.players.assign(kMaxReadyPlayers + 1, check.players[0]);
    EXPECT_FALSE(decode(encode(crowd), out));
}

TEST(NetProtocol, facing_quantizes_within_a_hundredth_of_a_degree) {
    for (float f : {0.0f, 0.001f, 1.0f, 3.14159f, 6.2f, -1.0f, 7.0f}) {
        float wrapped = std::fmod(f, 6.28318530718f);
        if (wrapped < 0.0f) {
            wrapped += 6.28318530718f;
        }
        float back = dequantizeFacing(quantizeFacing(f));
        float error = std::fabs(back - wrapped);
        error = std::min(error, 6.28318530718f - error);
        EXPECT_LT(error, 1e-4f) << f;
    }
}

TEST(NetProtocol, diff_names_each_changed_field_and_ignores_noise) {
    auto base = sampleEntity();
    EXPECT_EQ(0, diffEntity(base, base));

    auto moved = base;
    moved.position.x += 0.0005f;
    EXPECT_EQ(0, diffEntity(base, moved)) << "sub-millimetre motion is noise";
    moved.position.x += 0.01f;
    EXPECT_EQ(kFieldPosition, diffEntity(base, moved));

    auto hurt = base;
    hurt.hp = 3;
    EXPECT_EQ(kFieldVitals, diffEntity(base, hurt));

    auto dead = base;
    dead.dead = true;
    EXPECT_EQ(kFieldVitals, diffEntity(base, dead));

    auto swung = base;
    swung.anim = "g8a2";
    EXPECT_EQ(kFieldAnim, diffEntity(base, swung));

    auto rearmed = base;
    rearmed.armor = "g_a_class4001";
    EXPECT_EQ(kFieldWeapons, diffEntity(base, rearmed));

    auto opening = base;
    opening.doorTransition = 1;
    EXPECT_EQ(kFieldDoor, diffEntity(base, opening));

    auto unlocked = base;
    unlocked.locked = true;
    EXPECT_EQ(kFieldOpenLock, diffEntity(base, unlocked));

    auto turned = base;
    turned.facing += 0.1f;
    EXPECT_EQ(kFieldFacing, diffEntity(base, turned));

    auto retarget = base;
    retarget.attackTarget = 8;
    EXPECT_EQ(kFieldTarget, diffEntity(base, retarget));

    // ChangeToStandardFaction on the host: only the faction travels.
    auto turned_hostile = base;
    turned_hostile.faction = 3;
    EXPECT_EQ(kFieldFaction, diffEntity(base, turned_hostile));
    EXPECT_EQ(kFieldFaction, exactDiffEntity(base, turned_hostile));
    EntityState merged = base;
    mergeEntity(merged, turned_hostile, kFieldFaction);
    EXPECT_EQ(3, merged.faction);
    mergeEntity(merged, base, kFieldPosition);
    EXPECT_EQ(3, merged.faction) << "a delta without the faction keeps it";
}

TEST(NetProtocol, merge_copies_only_the_masked_fields) {
    EntityState dst;
    dst.id = 42;
    auto src = sampleEntity();
    mergeEntity(dst, src, kFieldPosition | kFieldVitals);
    EXPECT_EQ(src.position, dst.position);
    EXPECT_EQ(src.hp, dst.hp);
    EXPECT_TRUE(dst.anim.empty());
    EXPECT_TRUE(dst.tag.empty());
    mergeEntity(dst, src, kFieldIdentity);
    EXPECT_EQ(src.tag, dst.tag);
    EXPECT_EQ(src.key, dst.key);
}

namespace {

/** A minimal KEY V1 listing the given BIFs (no resources). */
std::string keyListing(const std::vector<std::string> &bifs) {
    std::string out(64, '\0');
    std::memcpy(out.data(), "KEY V1  ", 8);
    auto put32 = [](std::string &s, size_t at, uint32_t v) {
        for (int i = 0; i < 4; ++i) {
            s[at + i] = static_cast<char>((v >> (8 * i)) & 0xff);
        }
    };
    put32(out, 8, static_cast<uint32_t>(bifs.size()));
    put32(out, 12, 0);
    put32(out, 16, 64);
    size_t names = 64 + 12 * bifs.size();
    out.resize(names, '\0');
    for (size_t i = 0; i < bifs.size(); ++i) {
        size_t entry = 64 + 12 * i;
        put32(out, entry, 0);
        put32(out, entry + 4, static_cast<uint32_t>(out.size()));
        out[entry + 8] = static_cast<char>(bifs[i].size() + 1);
        out[entry + 9] = 0;
        out += bifs[i];
        out += '\0';
    }
    return out;
}

/** A small install in a temp folder, and a settings folder for the cache beside it. */
class FingerprintInstall {
public:
    explicit FingerprintInstall(const std::string &name) {
        _base = std::filesystem::temp_directory_path() / ("reone_fp_" + name);
        std::filesystem::remove_all(_base);
        root = _base / "game";
        settings = _base / "settings";
        std::filesystem::create_directories(root / "data");
        std::filesystem::create_directories(root / "Modules");
        std::filesystem::create_directories(root / "Override");
        std::filesystem::create_directories(root / "lips");
        std::filesystem::create_directories(root / "TexturePacks");
        std::filesystem::create_directories(root / "streamwaves");
        std::filesystem::create_directories(settings);
        write("chitin.key", keyListing({"data\\2da.bif", "data\\scripts.bif"}));
        write("data/2da.bif", "BIFFV1  two-da");
        write("data/scripts.bif", "BIFFV1  scripts");
        write("dialog.tlk", "TLK V3.0 lines");
        write("Modules/END_M01AA.rim", "rim");
        write("Modules/end_m01ab.rim", "rim2");
        write("Override/appearance.2da", "2DA V2.b");
        write("lips/end_m01aa_loc.mod", "lips");
        write("TexturePacks/swpc_tex_tpa.erf", "ERF V1.0 textures");
        write("streamwaves/n_trask01.wav", "RIFF voice");
    }

    ~FingerprintInstall() {
        std::error_code ec;
        std::filesystem::remove_all(_base, ec);
    }

    void write(const std::string &relative, const std::string &text) {
        std::ofstream out(root / relative, std::ios::binary | std::ios::trunc);
        out << text;
    }

    /** Moves a file's time on without touching its bytes (no sleeping). */
    void touch(const std::string &relative, int seconds) {
        auto path = root / relative;
        std::filesystem::last_write_time(path, std::filesystem::last_write_time(path) + std::chrono::seconds(seconds));
    }

    FingerprintRequest request() const {
        FingerprintRequest request;
        request.gamePath = root;
        request.settingsDir = settings;
        return request;
    }

    Fingerprint scan(FingerprintStats *stats = nullptr) const {
        return scanInstall(request(), stats);
    }

    std::filesystem::path base() const { return _base; }

    std::filesystem::path cacheFile() const { return fingerprintCacheFile(settings, root); }

    std::filesystem::path root;
    std::filesystem::path settings;

private:
    std::filesystem::path _base;
};

uint32_t bit(FileCategory category) {
    return fileCategoryBit(category);
}

} // namespace

TEST(NetFingerprint, content_hash_is_xxh64_and_independent_of_chunking) {
    EXPECT_EQ(0xef46db3751d8e999ull, contentHash("", 0));
    EXPECT_EQ(0x44bc2cf5ad770999ull, contentHash("abc", 3));
    // 32 bytes and more take the four-lane path. The first is python-xxhash's
    // README example; both were checked against an independent reference
    // written from the xxHash spec.
    EXPECT_EQ(0xfbcea83c8a378bf1ull, contentHash("Nobody inspects the spammish repetition", 39));
    EXPECT_EQ(0x0b242d361fda71bcull, contentHash("The quick brown fox jumps over the lazy dog", 43));
    std::string data;
    for (int i = 0; i < 1000; ++i) {
        data += static_cast<char>((i * 131) & 0xff);
    }
    auto whole = contentHash(data.data(), data.size());
    for (size_t step : {1u, 3u, 7u, 31u, 32u, 33u, 500u}) {
        ContentHash64 hash;
        for (size_t at = 0; at < data.size(); at += step) {
            hash.update(data.data() + at, std::min(step, data.size() - at));
        }
        EXPECT_EQ(whole, hash.value()) << "chunks of " << step;
    }
}

TEST(NetFingerprint, categories_cover_their_folders_only) {
    FingerprintInstall install("categories");
    auto base = install.scan();
    ASSERT_TRUE(base.present);
    EXPECT_EQ(base, install.scan()) << "fingerprints are stable";
    EXPECT_EQ(0u, differingFileCategories(base, base));

    struct Touch {
        const char *file;
        FileCategory category;
    };
    for (auto touch : std::initializer_list<Touch> {
             {"data/scripts.bif", FileCategory::Core},
             {"chitin.key", FileCategory::Core},
             {"Modules/end_m01ab.rim", FileCategory::Modules},
             {"dialog.tlk", FileCategory::Tlk},
             {"Override/appearance.2da", FileCategory::Override},
             {"lips/end_m01aa_loc.mod", FileCategory::Lips},
             {"TexturePacks/swpc_tex_tpa.erf", FileCategory::TexturePacks}}) {
        FingerprintInstall changed(std::string("categories_") + fileCategoryName(touch.category));
        auto before = changed.scan();
        EXPECT_EQ(base, before) << "the same files in another folder fingerprint the same";
        std::string original;
        {
            std::ifstream in(changed.root / touch.file, std::ios::binary);
            original.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        // Same size, other bytes: only content hashing sees it.
        auto edited = original;
        edited.back() = static_cast<char>(edited.back() ^ 0x20);
        changed.write(touch.file, edited);
        changed.touch(touch.file, 5);
        auto after = changed.scan();
        EXPECT_EQ(bit(touch.category), differingFileCategories(before, after)) << touch.file;
    }

    // Audio, video and our own files are not covered.
    install.write("streamwaves/n_trask01.wav", "RIFF other voice");
    std::filesystem::create_directories(install.root / "saves");
    std::ofstream(install.root / "saves" / "x.sav") << "save";
    std::ofstream(install.root / "reone.cfg") << "game=x";
    EXPECT_EQ(base, install.scan());
}

TEST(NetFingerprint, a_new_override_file_and_a_missing_bif_are_seen) {
    FingerprintInstall install("added");
    auto base = install.scan();
    install.write("Override/k_ai_master.ncs", "NCS V1.0");
    auto added = install.scan();
    EXPECT_EQ(bit(FileCategory::Override), differingFileCategories(base, added));
    std::filesystem::remove(install.root / "Override" / "k_ai_master.ncs");
    EXPECT_EQ(base, install.scan()) << "removing it again restores the fingerprint";

    std::filesystem::remove(install.root / "data" / "scripts.bif");
    EXPECT_EQ(bit(FileCategory::Core), differingFileCategories(base, install.scan()));
}

TEST(NetFingerprint, a_missing_folder_is_the_same_as_an_empty_one) {
    FingerprintInstall a("empty_a");
    FingerprintInstall b("empty_b");
    std::filesystem::remove(a.root / "Override" / "appearance.2da");
    std::filesystem::remove_all(b.root / "Override");
    EXPECT_EQ(a.scan(), b.scan());
}

TEST(NetFingerprint, the_cache_is_used_and_refreshed) {
    FingerprintInstall install("cache");
    FingerprintStats cold;
    auto first = install.scan(&cold);
    EXPECT_EQ(cold.files, cold.hashed) << "a cold scan reads every file";
    EXPECT_EQ(0u, cold.reused);
    EXPECT_TRUE(std::filesystem::exists(install.cacheFile()));
    EXPECT_EQ(std::string::npos, install.cacheFile().string().find(install.root.string())) << "never in the install";

    FingerprintStats warm;
    EXPECT_EQ(first, install.scan(&warm));
    EXPECT_EQ(0u, warm.hashed) << "a warm scan reads nothing";
    EXPECT_EQ(warm.files, warm.reused);

    // Size change: read again.
    install.write("Modules/end_m01ab.rim", "rim22");
    FingerprintStats sized;
    auto resized = install.scan(&sized);
    EXPECT_EQ(1u, sized.hashed);
    EXPECT_EQ(bit(FileCategory::Modules), differingFileCategories(first, resized));

    // Time change, same bytes: read again, same fingerprint.
    install.touch("dialog.tlk", 10);
    FingerprintStats timed;
    EXPECT_EQ(resized, install.scan(&timed));
    EXPECT_EQ(1u, timed.hashed);

    // A file removed drops out of the cache.
    FingerprintCache before;
    ASSERT_TRUE(before.load(install.cacheFile(), install.root));
    std::filesystem::remove(install.root / "lips" / "end_m01aa_loc.mod");
    FingerprintStats removed;
    auto gone = install.scan(&removed);
    EXPECT_EQ(0u, removed.hashed);
    EXPECT_EQ(bit(FileCategory::Lips), differingFileCategories(resized, gone));
    FingerprintCache after;
    ASSERT_TRUE(after.load(install.cacheFile(), install.root));
    EXPECT_EQ(before.size() - 1, after.size());
}

TEST(NetFingerprint, a_corrupt_cache_is_ignored_and_rebuilt) {
    FingerprintInstall install("corrupt");
    auto first = install.scan();
    auto file = install.cacheFile();
    for (const std::string garbage : {std::string("not a cache\n"), std::string("reone-fingerprint-cache 1 xxh64\nroot x\n"),
                                      std::string("\0\0\0\xff", 4)}) {
        {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out << garbage;
        }
        FingerprintCache cache;
        EXPECT_FALSE(cache.load(file, install.root));
        FingerprintStats stats;
        EXPECT_EQ(first, install.scan(&stats));
        EXPECT_EQ(stats.files, stats.hashed) << "nothing trusted from a corrupt cache";
        EXPECT_TRUE(cache.load(file, install.root)) << "rebuilt";
    }
    // Truncated: the end line is missing.
    std::string text;
    {
        std::ifstream in(file, std::ios::binary);
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    text.resize(text.rfind("end "));
    {
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out << text;
    }
    FingerprintCache truncated;
    EXPECT_FALSE(truncated.load(file, install.root));
    // Another root's cache is not used.
    FingerprintCache other;
    install.scan();
    EXPECT_FALSE(other.load(file, install.root / "elsewhere"));
}

TEST(NetFingerprint, the_k2_merge_is_its_own_category) {
    FingerprintInstall k1("k2merge_k1");
    FingerprintInstall k2("k2merge_k2");
    FingerprintRequest request;
    request.gamePath = k1.root;
    request.settingsDir = k1.settings;
    auto off = scanInstall(request);
    request.k2MergePath = k2.root;
    auto on = scanInstall(request);
    EXPECT_EQ(bit(FileCategory::K2Merged), differingFileCategories(off, on));
    k2.write("data/2da.bif", "BIFFV1  other");
    auto modded = scanInstall(request);
    EXPECT_EQ(bit(FileCategory::K2Merged), differingFileCategories(on, modded));
    EXPECT_NE(k1.cacheFile(), fingerprintCacheFile(k1.settings, k2.root)) << "one cache file per game root";
}

TEST(NetFingerprint, categories_spell_and_parse) {
    uint32_t mask = bit(FileCategory::Override) | bit(FileCategory::Core) | bit(FileCategory::K2Merged);
    EXPECT_EQ("core,override,k2merged", fileCategoryList(mask));
    EXPECT_EQ(mask, parseFileCategoryList("core,override,k2merged"));
    EXPECT_EQ(mask, parseFileCategoryList("k2merged, core ,override,bogus"));
    EXPECT_EQ(0u, parseFileCategoryList(""));
    EXPECT_EQ(0u, kRequiredFileCategories & (bit(FileCategory::Tlk) | bit(FileCategory::Lips) | bit(FileCategory::TexturePacks)));

    Fingerprint absent;
    Fingerprint some {true, 1, 2, 3};
    EXPECT_EQ(kAllFileCategories, differingFileCategories(absent, some));
    EXPECT_EQ("absent", describeFingerprint(absent));
}

TEST(NetFingerprint, the_worker_computes_the_same_fingerprint) {
    FingerprintInstall install("worker");
    auto expected = install.scan();
    FingerprintRequest request;
    request.gamePath = install.root;
    request.settingsDir = install.settings;
    InstallFingerprinter worker(request);
    ASSERT_TRUE(worker.waitFor(30000));
    EXPECT_TRUE(worker.ready());
    EXPECT_EQ(expected, worker.result());
    EXPECT_EQ(100, worker.percent());
}

namespace {

/** The engine's own rule for a loose folder's files (what coopFingerprintRequest sets). */
bool engineResourceExtension(const std::string &extension) {
    return reone::resource::getResTypeByExt(extension, false) != reone::resource::ResType::Invalid;
}

std::string readAll(const std::filesystem::path &path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

} // namespace

// Explorer, Finder and editors leave files the engine never mounts: they
// change no digest. What the engine would load still does.
TEST(NetFingerprint, files_the_engine_does_not_mount_are_not_covered) {
    FingerprintInstall install("junk");
    auto request = install.request();
    request.isResourceExtension = engineResourceExtension;
    std::filesystem::create_directories(install.root / "rims");
    install.write("rims/global.rim", "RIM global");
    auto base = scanInstall(request);
    ASSERT_TRUE(base.present);

    std::filesystem::create_directories(install.root / "Override" / "sub");
    std::filesystem::create_directories(install.root / "Modules" / "backup");
    for (auto junk : {"Override/Thumbs.db", "Override/.DS_Store", "Override/appearance.2da.bak", "Override/noextension",
                      "Override/sub/Thumbs.db", "Modules/Thumbs.db", "Modules/desktop.ini", "Modules/readme.txt",
                      "Modules/.DS_Store", "Modules/backup/end_m01aa.rim", "rims/Thumbs.db", "lips/Thumbs.db",
                      "TexturePacks/Thumbs.db"}) {
        install.write(junk, "junk");
    }
    EXPECT_EQ(base, scanInstall(request));

    install.write("Override/sub/k_ai_master.ncs", "NCS V1.0"); // the folder container mounts subfolders
    auto withScript = scanInstall(request);
    EXPECT_EQ(bit(FileCategory::Override), differingFileCategories(base, withScript));
    install.write("Override/readme.txt", "a mod's readme"); // .txt is a resource type: the engine mounts it
    auto withText = scanInstall(request);
    EXPECT_EQ(bit(FileCategory::Override), differingFileCategories(withScript, withText));
    install.write("Modules/tar_m02aa_dlg.erf", "ERF dialogue");
    EXPECT_EQ(bit(FileCategory::Modules), differingFileCategories(withText, scanInstall(request)));
}

TEST(NetFingerprint, an_absent_fingerprint_never_matches) {
    Fingerprint absent;
    Fingerprint some {true, 1, 2, 3};
    EXPECT_EQ(kAllFileCategories, differingFileCategories(absent, absent)) << "two unchecked installs are not a match";
    EXPECT_EQ(kAllFileCategories, differingFileCategories(some, absent));
    EXPECT_EQ(0u, differingFileCategories(some, some));
}

// A check that fails is a state of its own: ready, failed, with a reason.
TEST(NetFingerprint, a_failed_check_is_ready_and_says_why) {
    InstallFingerprinter worker(FingerprintRequest {});
    ASSERT_TRUE(worker.waitFor(30000));
    EXPECT_TRUE(worker.failed());
    EXPECT_FALSE(worker.result().present);
    EXPECT_FALSE(worker.error().empty());

    FingerprintInstall install("worker_ok");
    InstallFingerprinter ok(install.request());
    ASSERT_TRUE(ok.waitFor(30000));
    EXPECT_FALSE(ok.failed());
    EXPECT_TRUE(ok.error().empty());
}

// A cache that cannot be read or written means no cache, never a failed check.
TEST(NetFingerprint, a_cache_that_cannot_be_used_is_only_skipped) {
    FingerprintInstall install("cache_blocked");
    auto expected = install.scan();
    std::filesystem::remove_all(install.settings / "fingerprints");
    std::ofstream(install.settings / "fingerprints") << "a file where the cache folder goes";
    FingerprintStats first, second;
    EXPECT_EQ(expected, install.scan(&first));
    EXPECT_EQ(expected, install.scan(&second));
    EXPECT_EQ(second.files, second.hashed) << "nothing could be cached";

    // A line longer than any path is a corrupt cache, not a long read.
    std::filesystem::remove(install.settings / "fingerprints");
    install.scan();
    std::string text = readAll(install.cacheFile());
    auto at = text.find('\n', text.find('\n') + 1) + 1; // after the root line
    text.insert(at, "0000000000000001 1 1 " + std::string(100000, 'x') + "\n");
    std::ofstream(install.cacheFile(), std::ios::binary | std::ios::trunc) << text;
    FingerprintCache cache;
    EXPECT_FALSE(cache.load(install.cacheFile(), install.root));
}

// A file must be read whole: fewer bytes than its size said is not its hash.
TEST(NetFingerprint, a_short_read_has_no_hash_and_is_not_cached) {
    FingerprintInstall install("short");
    auto path = install.root / "dialog.tlk";
    auto size = std::filesystem::file_size(path);
    auto whole = fileContentHash(path, size);
    ASSERT_TRUE(whole.has_value());
    EXPECT_EQ(contentHash("TLK V3.0 lines", 14), *whole);
    EXPECT_FALSE(fileContentHash(path, size + 1).has_value()) << "the file was shorter than its size";
    EXPECT_FALSE(fileContentHash(path, size - 1).has_value()) << "the file grew under the scan";
    EXPECT_FALSE(fileContentHash(install.root / "missing.2da", 0).has_value());

#ifdef _WIN32
    // A file the scan cannot open (locked by another program) counts as
    // missing, is not cached, and is read again next time.
    auto base = install.scan();
    install.write("Override/locked.2da", "2DA V2.b locked");
    int fd = -1;
    ASSERT_EQ(0, _wsopen_s(&fd, (install.root / "Override" / "locked.2da").c_str(), _O_RDONLY | _O_BINARY, _SH_DENYRW, _S_IREAD));
    FingerprintStats locked;
    auto unreadable = install.scan(&locked);
    _close(fd);
    EXPECT_EQ(1u, locked.unreadable);
    EXPECT_NE(base, unreadable);
    EXPECT_EQ(std::string::npos, readAll(install.cacheFile()).find("locked.2da")) << "not cached";
    FingerprintStats again;
    auto readable = install.scan(&again);
    EXPECT_EQ(1u, again.hashed) << "not cached while it could not be read";
    EXPECT_EQ(0u, again.unreadable);
    EXPECT_EQ(bit(FileCategory::Override), differingFileCategories(unreadable, readable));
#endif
}

// K1 mounts streamwaves/ and streammusic/ as ordinary loose folders: a 2DA
// there outranks override's and is covered; their audio is not.
TEST(NetFingerprint, k1_stream_folders_count_their_non_audio_resources) {
    FingerprintInstall install("streams");
    auto request = install.request();
    request.kotor1 = true;
    request.isResourceExtension = engineResourceExtension;
    auto base = scanInstall(request);
    install.write("streamwaves/n_trask01.wav", "RIFF another voice");
    std::filesystem::create_directories(install.root / "StreamMusic");
    install.write("StreamMusic/mus_theme.mp3", "ID3 music");
    EXPECT_EQ(base, scanInstall(request)) << "audio is not covered";
    install.write("streamwaves/appearance.2da", "2DA V2.b streamed");
    auto twoDa = scanInstall(request);
    EXPECT_EQ(bit(FileCategory::Override), differingFileCategories(base, twoDa));
    install.write("StreamMusic/feat.2da", "2DA V2.b");
    EXPECT_EQ(bit(FileCategory::Override), differingFileCategories(twoDa, scanInstall(request)));

    // TSL reads its stream folders only as audio.
    auto tsl = install.request();
    auto tslBase = scanInstall(tsl);
    install.write("streamwaves/feat.2da", "2DA V2.b");
    EXPECT_EQ(tslBase, scanInstall(tsl));

    // K1's players.* is core.
    auto beforePlayers = scanInstall(request);
    install.write("players.erf", "ERF players");
    EXPECT_EQ(bit(FileCategory::Core), differingFileCategories(beforePlayers, scanInstall(request)));
}

// A TSL --root content folder's override/, modules/, lips/ and dialog.tlk are
// mounted over the game's, so they count in those categories.
TEST(NetFingerprint, a_content_root_is_covered) {
    FingerprintInstall install("content");
    auto contentRoot = install.base() / "content";
    std::filesystem::create_directories(contentRoot / "override");
    std::filesystem::create_directories(contentRoot / "modules");
    std::filesystem::create_directories(contentRoot / "lips");
    auto request = install.request();
    request.contentRoots = {contentRoot};
    auto base = scanInstall(request);
    EXPECT_EQ(install.scan(), base) << "an empty content root adds nothing";

    struct Add {
        const char *file;
        FileCategory category;
    };
    auto before = base;
    for (auto add : std::initializer_list<Add> {
             {"override/feat.2da", FileCategory::Override},
             {"modules/203tel.mod", FileCategory::Modules},
             {"lips/203tel_loc.mod", FileCategory::Lips},
             {"dialog.tlk", FileCategory::Tlk}}) {
        std::ofstream(contentRoot / add.file, std::ios::binary) << "content " << add.file;
        auto after = scanInstall(request);
        EXPECT_EQ(bit(add.category), differingFileCategories(before, after)) << add.file;
        before = after;
    }
    // The same file in the game's override and a content root's is not the same coverage.
    auto moved = install.request();
    install.write("Override/feat.2da", "content override/feat.2da");
    std::filesystem::remove(contentRoot / "override" / "feat.2da");
    moved.contentRoots = {contentRoot};
    EXPECT_EQ(bit(FileCategory::Override), differingFileCategories(before, scanInstall(moved)));
    EXPECT_NE(fingerprintCacheFile(install.settings, install.root), fingerprintCacheFile(install.settings, contentRoot));
}

// A scan stopped part way keeps what it read: the next one reads only the rest.
TEST(NetFingerprint, a_cancelled_scan_caches_what_it_read) {
    FingerprintInstall install("cancel");
    FingerprintStats full;
    auto expected = install.scan(&full);
    std::filesystem::remove_all(install.settings / "fingerprints");

    std::atomic<bool> cancel {false};
    auto request = install.request();
    request.onFileRead = [&](uint64_t filesRead) {
        if (filesRead == 3) {
            cancel = true;
        }
    };
    FingerprintStats stopped;
    EXPECT_FALSE(scanInstall(request, &stopped, &cancel).present);
    EXPECT_EQ(3u, stopped.hashed);
    FingerprintCache partial;
    ASSERT_TRUE(partial.load(install.cacheFile(), install.root));
    EXPECT_EQ(3u, partial.size());

    FingerprintStats rest;
    EXPECT_EQ(expected, install.scan(&rest));
    EXPECT_EQ(full.files - 3, rest.hashed);
    EXPECT_EQ(3u, rest.reused);
}

// One TSL install is the K2 merge's source in a K1 session and the game in a
// TSL session. Neither scan evicts the other's entries from its cache.
TEST(NetFingerprint, a_scan_keeps_cache_entries_outside_what_it_covered) {
    FingerprintInstall k1("scope_k1");
    FingerprintInstall tsl("scope_tsl");
    FingerprintRequest tslGame;
    tslGame.gamePath = tsl.root;
    tslGame.settingsDir = k1.settings; // one settings folder for both games
    FingerprintStats cold;
    auto tslPrint = scanInstall(tslGame, &cold);

    FingerprintRequest k1Merged = k1.request();
    k1Merged.k2MergePath = tsl.root;
    scanInstall(k1Merged);

    FingerprintStats warm;
    EXPECT_EQ(tslPrint, scanInstall(tslGame, &warm));
    EXPECT_EQ(0u, warm.hashed) << "the merge scan kept the TSL session's entries";
    EXPECT_EQ(warm.files, warm.reused);

    // A covered file that is gone still drops out.
    FingerprintCache before;
    ASSERT_TRUE(before.load(fingerprintCacheFile(k1.settings, tsl.root), tsl.root));
    std::filesystem::remove(tsl.root / "TexturePacks" / "swpc_tex_tpa.erf");
    scanInstall(k1Merged);
    FingerprintCache after;
    ASSERT_TRUE(after.load(fingerprintCacheFile(k1.settings, tsl.root), tsl.root));
    EXPECT_EQ(before.size() - 1, after.size());
}

// Names that differ only in case (a case-sensitive file system) give the same
// digest every time, and the cache never mixes them up. (On Windows both
// writes land in one file: the test then only checks stability.)
TEST(NetFingerprint, a_case_collision_is_resolved_the_same_way_every_time) {
    FingerprintInstall install("collide");
    install.write("Override/Feat.2da", "upper");
    install.write("Override/feat.2da", "lower");
    auto first = install.scan();
    EXPECT_EQ(first, install.scan()) << "warm";
    std::filesystem::remove_all(install.settings / "fingerprints");
    EXPECT_EQ(first, install.scan()) << "cold";
}

// A damaged or hostile chitin.key names no file outside the game folder and
// never indexes past its end.
TEST(NetFingerprint, key_bif_names_skip_empty_and_escaping_names) {
    FingerprintInstall install("keybifs");
    // Seven named entries, and an eighth with an empty name whose offset is the end of the file.
    auto put32 = [](std::string &s, size_t at, uint32_t v) {
        for (int i = 0; i < 4; ++i) {
            s[at + i] = static_cast<char>((v >> (8 * i)) & 0xff);
        }
    };
    uint32_t count = 8;
    std::string table(64 + 12 * count, '\0');
    std::memcpy(table.data(), "KEY V1  ", 8);
    put32(table, 8, count);
    put32(table, 16, 64);
    std::string names;
    size_t namesAt = table.size();
    auto inputs = std::vector<std::string> {"data\\2da.bif", "..\\evil.bif", "data\\..\\..\\evil.bif", "c:\\windows\\x.bif",
                                            "\\abs.bif", "data:stream.bif", "data\\..bif.bif"};
    for (size_t i = 0; i < inputs.size(); ++i) {
        put32(table, 64 + 12 * i + 4, static_cast<uint32_t>(namesAt + names.size()));
        table[64 + 12 * i + 8] = static_cast<char>(inputs[i].size() + 1);
        names += inputs[i];
        names += '\0';
    }
    size_t end = namesAt + names.size();
    put32(table, 64 + 12 * 7 + 4, static_cast<uint32_t>(end)); // nameSize stays 0
    install.write("chitin.key", table + names);
    auto bifs = keyBifNames(install.root / "chitin.key");
    EXPECT_EQ((std::vector<std::string> {"data/2da.bif", "data/..bif.bif"}), bifs);

    // A file outside the game folder never counts.
    auto before = install.scan();
    std::ofstream(install.base() / "evil.bif") << "outside";
    EXPECT_EQ(before, install.scan());
}

// Timing on a real install (read only; the cache goes to a temp folder):
// REONE_FINGERPRINT_TIMING=<game dir> tests --gtest_filter=*real_install*
TEST(NetFingerprint, real_install_cold_and_warm_timing) {
    const char *game = std::getenv("REONE_FINGERPRINT_TIMING");
    if (!game || !*game) {
        GTEST_SKIP() << "set REONE_FINGERPRINT_TIMING to a game folder";
    }
    auto settings = std::filesystem::temp_directory_path() / "reone_fp_timing";
    std::filesystem::remove_all(settings);
    FingerprintRequest request;
    request.gamePath = game;
    request.settingsDir = settings;
    FingerprintStats cold, warm;
    auto a = scanInstall(request, &cold);
    auto b = scanInstall(request, &warm);
    EXPECT_EQ(a, b);
    std::printf("fingerprint cold: %llu files, %llu MB read, %.2f s\n", static_cast<unsigned long long>(cold.files),
                static_cast<unsigned long long>(cold.bytesHashed >> 20), cold.seconds);
    std::printf("fingerprint warm: %llu files, %llu read, %.3f s\n", static_cast<unsigned long long>(warm.files),
                static_cast<unsigned long long>(warm.hashed), warm.seconds);
    std::printf("fingerprint: %s\n", describeFingerprint(a).c_str());
    std::filesystem::remove_all(settings);
}

TEST(NetTransport, loopback_delivers_in_order_and_reports_close) {
    auto [host, client] = createLoopbackPair();
    std::vector<TransportEvent> events;
    host->poll(events);
    ASSERT_EQ(1u, events.size());
    EXPECT_EQ(TransportEventType::Connected, events[0].type);
    auto connection = events[0].connection;
    events.clear();
    client->poll(events);
    ASSERT_EQ(1u, events.size());
    EXPECT_EQ(TransportEventType::Connected, events[0].type);

    EXPECT_TRUE(client->send(connection, {1, 2}, SendMode::Reliable));
    EXPECT_TRUE(client->send(connection, {3}, SendMode::Reliable));
    events.clear();
    host->poll(events);
    ASSERT_EQ(2u, events.size());
    EXPECT_EQ((std::vector<uint8_t> {1, 2}), events[0].data);
    EXPECT_EQ((std::vector<uint8_t> {3}), events[1].data);
    EXPECT_EQ(3u, client->stats().bytesSent);
    EXPECT_EQ(3u, host->stats().bytesReceived);

    host->close(connection, "kicked");
    events.clear();
    client->poll(events);
    ASSERT_EQ(1u, events.size());
    EXPECT_EQ(TransportEventType::Disconnected, events[0].type);
    EXPECT_EQ("kicked", events[0].reason);
    EXPECT_FALSE(client->send(connection, {4}, SendMode::Reliable));
}

TEST(NetTransport, socket_transport_rejects_a_malformed_address) {
    if (!socketTransportAvailable()) {
        GTEST_SKIP() << "built without GameNetworkingSockets";
    }
    std::string error;
    EXPECT_EQ(nullptr, createClientTransport("not an address", error));
    EXPECT_FALSE(error.empty());
}

// A real GameNetworkingSockets host and client over UDP on the loopback address:
// connect, exchange reliable messages both ways in order, then close.
TEST(NetTransport, socket_host_and_client_exchange_messages_over_loopback_udp) {
    if (!socketTransportAvailable()) {
        GTEST_SKIP() << "built without GameNetworkingSockets";
    }
    std::string error;
    auto host = createHostTransport(27931, 2, error);
    ASSERT_TRUE(host) << error;
    auto client = createClientTransport("127.0.0.1:27931", error);
    ASSERT_TRUE(client) << error;

    ConnectionId clientOnHost = 0;
    ConnectionId hostOnClient = 0;
    bool hostSawClient = false;
    std::vector<std::vector<uint8_t>> atHost;
    std::vector<std::vector<uint8_t>> atClient;
    bool sent = false;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (std::chrono::steady_clock::now() < deadline && (atHost.size() < 3 || atClient.size() < 3)) {
        std::vector<TransportEvent> events;
        host->poll(events);
        for (auto &event : events) {
            if (event.type == TransportEventType::Connected) {
                clientOnHost = event.connection;
                hostSawClient = true;
            } else if (event.type == TransportEventType::Message) {
                atHost.push_back(event.data);
            }
        }
        events.clear();
        client->poll(events);
        for (auto &event : events) {
            if (event.type == TransportEventType::Connected) {
                hostOnClient = event.connection;
            } else if (event.type == TransportEventType::Message) {
                atClient.push_back(event.data);
            }
        }
        if (!sent && hostSawClient && hostOnClient) {
            for (uint8_t i = 1; i <= 3; ++i) {
                EXPECT_TRUE(host->send(clientOnHost, {i, 'h'}, SendMode::Reliable));
                EXPECT_TRUE(client->send(hostOnClient, {i, 'c'}, SendMode::Reliable));
            }
            sent = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    ASSERT_TRUE(hostSawClient) << "the client never connected";
    ASSERT_EQ(3u, atHost.size());
    ASSERT_EQ(3u, atClient.size());
    for (uint8_t i = 0; i < 3; ++i) {
        EXPECT_EQ((std::vector<uint8_t> {static_cast<uint8_t>(i + 1), 'c'}), atHost[i]) << "client to host, in order";
        EXPECT_EQ((std::vector<uint8_t> {static_cast<uint8_t>(i + 1), 'h'}), atClient[i]) << "host to client, in order";
    }
}

// Review R3 with the real transport: a client floods the host; each poll takes
// a bounded amount, the rest arrives on later polls in order, and a message
// over the client limit is refused without its bytes being copied.
TEST(NetTransport, socket_host_drains_a_flood_within_its_per_poll_budget) {
    if (!socketTransportAvailable()) {
        GTEST_SKIP() << "built without GameNetworkingSockets";
    }
    std::string error;
    auto host = createHostTransport(27097, 2, error);
    ASSERT_TRUE(host) << error;
    auto client = createClientTransport("127.0.0.1:27097", error);
    ASSERT_TRUE(client) << error;

    constexpr int kFlood = 1500;
    ConnectionId hostOnClient = 0;
    bool hostSawClient = false;
    bool sent = false;
    std::vector<int> order;
    size_t refused = 0;
    size_t refusedBytes = 0;
    size_t largestPoll = 0;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    while (std::chrono::steady_clock::now() < deadline && (order.size() < kFlood || !refused)) {
        std::vector<TransportEvent> events;
        host->poll(events);
        size_t messages = 0;
        size_t bytes = 0;
        for (auto &event : events) {
            if (event.type == TransportEventType::Connected) {
                hostSawClient = true;
            } else if (event.type == TransportEventType::Message) {
                ++messages;
                bytes += event.data.size();
                if (event.oversizedBytes) {
                    ++refused;
                    refusedBytes = event.oversizedBytes;
                    EXPECT_TRUE(event.data.empty()) << "an oversized message is not copied";
                } else {
                    ASSERT_GE(event.data.size(), 3u);
                    order.push_back(event.data[1] | (event.data[2] << 8));
                }
            }
        }
        EXPECT_LE(messages, 512u);
        EXPECT_LE(bytes, 1024u * 1024u);
        largestPoll = std::max(largestPoll, messages);
        events.clear();
        client->poll(events);
        for (auto &event : events) {
            if (event.type == TransportEventType::Connected) {
                hostOnClient = event.connection;
            }
        }
        if (!sent && hostSawClient && hostOnClient) {
            for (int i = 0; i < kFlood; ++i) {
                std::vector<uint8_t> message(300, static_cast<uint8_t>(MessageType::Command));
                message[1] = static_cast<uint8_t>(i & 0xff);
                message[2] = static_cast<uint8_t>(i >> 8);
                ASSERT_TRUE(client->send(hostOnClient, message, SendMode::Reliable)) << i;
                if (i == kFlood / 2) {
                    ASSERT_TRUE(client->send(hostOnClient, std::vector<uint8_t>(kMaxClientMessageBytes + 1000, static_cast<uint8_t>(MessageType::Command)), SendMode::Reliable));
                }
            }
            sent = true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    ASSERT_TRUE(hostSawClient);
    ASSERT_EQ(static_cast<size_t>(kFlood), order.size()) << "legitimate messages all arrive";
    for (int i = 0; i < kFlood; ++i) {
        ASSERT_EQ(i, order[i]) << "in order";
    }
    EXPECT_EQ(1u, refused);
    EXPECT_EQ(kMaxClientMessageBytes + 1000, refusedBytes);
    EXPECT_LE(largestPoll, 512u);
}

TEST(NetEntityDiff, a_look_change_is_its_own_field) {
    EntityState base;
    base.id = 1;
    EntityState named = base;
    named.look.playerName = "John";
    EXPECT_EQ(kFieldLook, diffEntity(base, named));
    EXPECT_EQ(kFieldLook, exactDiffEntity(base, named));
    EntityState equipped = named;
    equipped.look.slots.push_back({9, "g_i_implant01"});
    EXPECT_EQ(kFieldLook, diffEntity(named, equipped));
    EntityState merged = base;
    mergeEntity(merged, equipped, kFieldLook);
    EXPECT_EQ(equipped.look, merged.look);
    EXPECT_EQ(0, diffEntity(equipped, merged));
}
