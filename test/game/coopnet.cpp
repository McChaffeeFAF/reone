/* Copyright (c) 2026 The reone project contributors */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "../fixtures/engine.h"
#include "../fixtures/game.h"
#include "../fixtures/scene.h"
#include "reone/game/action.h"
#include "reone/game/coopcommand.h"
#include "reone/game/coopidmap.h"
#include "reone/game/coopreplication.h"
#include "reone/game/coopsession.h"
#include "reone/game/game.h"
#include "reone/game/object/area.h"
#include "reone/game/object/creature.h"
#include "reone/game/object/door.h"
#include "reone/game/object/module.h"
#include "reone/game/object/placeable.h"
#include "reone/game/party.h"
#include "reone/game/script/runner.h"
#include "reone/net/protocol.h"
#include "reone/resource/gff.h"
#include "reone/net/transport.h"
#include "reone/scene/collision.h"

using namespace reone;
using namespace reone::game;
using namespace reone::resource;
using namespace testing;

namespace net = reone::net;

// ID mapping

TEST(CoopIdMap, binds_both_ways_and_rebinding_replaces) {
    NetIdMap ids;
    ids.bind(10, 100);
    ids.bind(11, 101);
    EXPECT_EQ(100u, *ids.local(10));
    EXPECT_EQ(11u, *ids.host(101));
    EXPECT_FALSE(ids.local(12).has_value());

    // A host id moves to a new local copy: the old local is released.
    ids.bind(10, 102);
    EXPECT_EQ(102u, *ids.local(10));
    EXPECT_FALSE(ids.host(100).has_value());

    // A local copy taken by another host id loses its old binding.
    ids.bind(12, 101);
    EXPECT_FALSE(ids.local(11).has_value());
    EXPECT_EQ(12u, *ids.host(101));
    EXPECT_EQ(2u, ids.size());

    ids.unbindHost(12);
    EXPECT_FALSE(ids.host(101).has_value());
    ids.clear();
    EXPECT_EQ(0u, ids.size());
}

TEST(CoopIdMap, load_keys_ignore_ids_and_match_across_installs) {
    // The same GIT loaded by two engines whose registries were at different
    // counters: different ids, the same keys in the same order.
    std::vector<LoadEntry> host {
        {40, 5, "end_trask", "end_trask", 12.34f, 56.78f},
        {41, 10, "end_door01", "end_door01", 1.0f, 2.0f},
        {42, 5, "end_sith", "end_sith01", 3.0f, 4.0f},
        {43, 5, "end_sith", "end_sith01", 3.0f, 4.0f},
    };
    auto client = host;
    for (auto &entry : client) {
        entry.id += 1000;
    }
    client[0].tag = "END_TRASK"; // tags compare case-insensitively
    auto hostKeys = assignLoadKeys(host);
    auto clientKeys = assignLoadKeys(client);
    ASSERT_EQ(hostKeys.size(), clientKeys.size());
    for (size_t i = 0; i < hostKeys.size(); ++i) {
        EXPECT_EQ(hostKeys[i].second, clientKeys[i].second);
        EXPECT_EQ(hostKeys[i].first + 1000, clientKeys[i].first);
    }
    EXPECT_EQ("5:end_trask:end_trask:123:568", hostKeys[0].second);
    // Identical twins are told apart by load order.
    EXPECT_EQ(hostKeys[2].second + "#1", hostKeys[3].second);
}

TEST(CoopIdMap, load_keys_separate_objects_by_position_and_type) {
    std::vector<LoadEntry> entries {
        {1, 5, "a", "t", 0.0f, 0.0f},
        {2, 5, "a", "t", 0.2f, 0.0f},
        {3, 9, "a", "t", 0.0f, 0.0f},
    };
    auto keys = assignLoadKeys(entries);
    EXPECT_NE(keys[0].second, keys[1].second);
    EXPECT_NE(keys[0].second, keys[2].second);
    EXPECT_EQ(std::string::npos, keys[1].second.find('#'));
}

TEST(CoopRateLimiter, allows_a_burst_per_second_then_slides) {
    CoopRateLimiter limiter;
    for (int i = 0; i < 15; ++i) {
        EXPECT_TRUE(limiter.allow(100, 30));
    }
    EXPECT_FALSE(limiter.allow(100, 30));
    EXPECT_FALSE(limiter.allow(129, 30));
    EXPECT_TRUE(limiter.allow(130, 30));
}

// Command validation and the host session

class CoopNetTest : public Test {
protected:
    void SetUp() override {
        _engine.init();
        _game = std::make_unique<Game>(GameID::KotOR, std::filesystem::path {}, _engine.options(), _engine.services(), _console);
        _game->initLocalServices();
        ON_CALL(_engine.sceneModule().graphs(), get(_)).WillByDefault(ReturnRef(_sceneGraph));
        ON_CALL(_sceneGraph, testElevation(_, _))
            .WillByDefault(Invoke([](const glm::vec3 &position, scene::Collision &collision) {
                collision.intersection = glm::vec3(position.x, position.y, 0.0f);
                collision.user = nullptr;
                return true;
            }));
        EXPECT_CALL(_engine.resourceModule().scripts(), get(_))
            .Times(AnyNumber())
            .WillRepeatedly(Return(std::shared_ptr<script::ScriptProgram>()));
        _area = _game->newArea();
        TestGameModule::setActiveModuleArea(*_game, _area);
        TestGameModule::setCurrentScreen(*_game, static_cast<int>(Game::Screen::InGame));

        _player = addCreature("player", glm::vec3(0.0f), Faction::Player);
        _game->party().addMember(kNpcPlayer, _player);
        _game->party().setPlayer(_player);
        _trask = addCreature("end_trask", glm::vec3(2.0f, 0.0f, 0.0f), Faction::Friendly1);
        _sith = addCreature("end_sith", glm::vec3(10.0f, 0.0f, 0.0f), Faction::Hostile1);
        _farSith = addCreature("end_sith_far", glm::vec3(500.0f, 0.0f, 0.0f), Faction::Hostile1);
        _door = _game->newDoor();
        _door->setTag("end_door02");
        _door->setPosition(glm::vec3(5.0f, 5.0f, 0.0f));
        _area->add(_door);
    }

    std::shared_ptr<Creature> addCreature(const std::string &tag, glm::vec3 position, Faction faction) {
        auto creature = _game->newCreature();
        creature->setTag(tag);
        creature->setPosition(position);
        creature->setFaction(faction);
        creature->setCurrentHitPoints(10);
        _area->add(creature);
        return creature;
    }

    void traskJoins() {
        _game->party().addAvailableMember(0, _trask);
        ASSERT_TRUE(_game->party().addMember(0, _trask));
    }

    net::CommandReject check(net::CommandType type, uint32_t target = 0, uint32_t controlled = 0, uint32_t actor = 0) {
        net::Command command;
        command.type = type;
        command.target = target;
        command.actor = actor ? actor : _trask->id();
        command.point = {3.0f, 1.0f, 0.0f};
        CoopCommandTargets targets;
        return validateCoopCommand(*_game, command, controlled ? controlled : _trask->id(), targets);
    }

    TestEngine _engine;
    StubConsole _console;
    NiceMock<scene::MockSceneGraph> _sceneGraph;
    std::unique_ptr<Game> _game;
    std::shared_ptr<Area> _area;
    std::shared_ptr<Creature> _player;
    std::shared_ptr<Creature> _trask;
    std::shared_ptr<Creature> _sith;
    std::shared_ptr<Creature> _farSith;
    std::shared_ptr<Door> _door;
};

TEST_F(CoopNetTest, a_client_drives_only_its_own_live_party_creature) {
    traskJoins();
    net::Command command;
    command.type = net::CommandType::Cancel;
    command.actor = _trask->id();
    CoopCommandTargets targets;
    EXPECT_EQ(net::CommandReject::NoSlot, validateCoopCommand(*_game, command, 0, targets));
    EXPECT_EQ(net::CommandReject::None, check(net::CommandType::Cancel));
    // Claiming the host's own character.
    EXPECT_EQ(net::CommandReject::NotControlled, check(net::CommandType::Cancel, 0, _trask->id(), _player->id()));
    // The slot names a creature that is not in the party.
    EXPECT_EQ(net::CommandReject::ActorUnavailable, check(net::CommandType::Cancel, 0, _sith->id(), _sith->id()));
    _trask->setCurrentHitPoints(0);
    EXPECT_EQ(net::CommandReject::ActorUnavailable, check(net::CommandType::Cancel));
}

TEST_F(CoopNetTest, story_state_the_host_owns_blocks_input) {
    traskJoins();
    TestGameModule::setCurrentScreen(*_game, static_cast<int>(Game::Screen::Conversation));
    EXPECT_EQ(net::CommandReject::Busy, check(net::CommandType::MoveTo));
    // Menus and containers do not pause co-op, so they do not block input.
    TestGameModule::setCurrentScreen(*_game, static_cast<int>(Game::Screen::InGameMenu));
    EXPECT_EQ(net::CommandReject::None, check(net::CommandType::MoveTo));
    TestGameModule::setCurrentScreen(*_game, static_cast<int>(Game::Screen::InGame));
    _trask->setCommandable(false);
    EXPECT_EQ(net::CommandReject::Busy, check(net::CommandType::MoveTo));
}

TEST_F(CoopNetTest, targets_must_exist_in_the_area_within_reach) {
    traskJoins();
    EXPECT_EQ(net::CommandReject::None, check(net::CommandType::Attack, _sith->id()));
    EXPECT_EQ(net::CommandReject::TargetTooFar, check(net::CommandType::Attack, _farSith->id()));
    EXPECT_EQ(net::CommandReject::TargetInvalid, check(net::CommandType::Attack, 0));
    EXPECT_EQ(net::CommandReject::TargetInvalid, check(net::CommandType::Attack, 999999));
    // No friendly fire on the party, and not on oneself.
    EXPECT_EQ(net::CommandReject::TargetInvalid, check(net::CommandType::Attack, _player->id()));
    EXPECT_EQ(net::CommandReject::TargetInvalid, check(net::CommandType::Attack, _trask->id()));
    _sith->setCurrentHitPoints(0);
    EXPECT_EQ(net::CommandReject::TargetInvalid, check(net::CommandType::Attack, _sith->id()));
    // An object the area does not hold.
    auto elsewhere = _game->newCreature();
    EXPECT_EQ(net::CommandReject::TargetInvalid, check(net::CommandType::Attack, elsewhere->id()));
}

TEST_F(CoopNetTest, doors_points_items_feats_and_powers_are_checked) {
    traskJoins();
    EXPECT_EQ(net::CommandReject::None, check(net::CommandType::OpenDoor, _door->id()));
    EXPECT_EQ(net::CommandReject::TargetInvalid, check(net::CommandType::OpenDoor, _sith->id()));
    EXPECT_EQ(net::CommandReject::None, check(net::CommandType::UseObject, _door->id()));

    net::Command far;
    far.type = net::CommandType::MoveTo;
    far.actor = _trask->id();
    far.point = {400.0f, 0.0f, 0.0f};
    CoopCommandTargets targets;
    EXPECT_EQ(net::CommandReject::PointInvalid, validateCoopCommand(*_game, far, _trask->id(), targets));

    net::Command item;
    item.type = net::CommandType::UseItem;
    item.actor = _trask->id();
    item.item = "g_i_medeqpmnt01";
    EXPECT_EQ(net::CommandReject::ItemUnavailable, validateCoopCommand(*_game, item, _trask->id(), targets));

    net::Command feat;
    feat.type = net::CommandType::UseFeat;
    feat.actor = _trask->id();
    feat.target = _sith->id();
    feat.param = 8;
    EXPECT_EQ(net::CommandReject::FeatUnavailable, validateCoopCommand(*_game, feat, _trask->id(), targets));

    net::Command power;
    power.type = net::CommandType::UsePower;
    power.actor = _trask->id();
    power.param = 5;
    EXPECT_EQ(net::CommandReject::PowerUnavailable, validateCoopCommand(*_game, power, _trask->id(), targets));
}

TEST_F(CoopNetTest, skills_go_on_objects_and_only_the_object_skills) {
    traskJoins();
    net::Command skill;
    skill.type = net::CommandType::UseSkill;
    skill.actor = _trask->id();
    skill.target = _door->id();
    skill.param = static_cast<int>(SkillType::Security);
    CoopCommandTargets targets;
    ASSERT_EQ(net::CommandReject::None, validateCoopCommand(*_game, skill, _trask->id(), targets));
    executeCoopCommand(*_game, skill, targets);
    ASSERT_EQ(1u, _trask->actions().size());
    EXPECT_EQ(ActionType::UseSkill, _trask->actions().front()->type());

    skill.param = static_cast<int>(SkillType::Persuade);
    EXPECT_EQ(net::CommandReject::SkillUnavailable, validateCoopCommand(*_game, skill, _trask->id(), targets));
    skill.param = 99;
    EXPECT_EQ(net::CommandReject::SkillUnavailable, validateCoopCommand(*_game, skill, _trask->id(), targets));
    skill.param = static_cast<int>(SkillType::Security);
    skill.target = _sith->id();
    EXPECT_EQ(net::CommandReject::TargetInvalid, validateCoopCommand(*_game, skill, _trask->id(), targets));
    skill.target = 0;
    EXPECT_EQ(net::CommandReject::TargetInvalid, validateCoopCommand(*_game, skill, _trask->id(), targets));
}

TEST_F(CoopNetTest, validated_commands_queue_the_actions_a_click_queues) {
    traskJoins();
    net::Command attack;
    attack.type = net::CommandType::Attack;
    attack.actor = _trask->id();
    attack.target = _sith->id();
    CoopCommandTargets targets;
    ASSERT_EQ(net::CommandReject::None, validateCoopCommand(*_game, attack, _trask->id(), targets));
    executeCoopCommand(*_game, attack, targets);
    ASSERT_EQ(1u, _trask->actions().size());
    EXPECT_EQ(ActionType::AttackObject, _trask->actions().front()->type());
    EXPECT_TRUE(_trask->actions().front()->isUserAction());

    net::Command move;
    move.type = net::CommandType::MoveTo;
    move.actor = _trask->id();
    move.point = {4.0f, 3.0f, 0.0f};
    ASSERT_EQ(net::CommandReject::None, validateCoopCommand(*_game, move, _trask->id(), targets));
    executeCoopCommand(*_game, move, targets);
    ASSERT_EQ(1u, _trask->actions().size()) << "a new command replaces the old one";
    EXPECT_EQ(ActionType::MoveToLocation, _trask->actions().front()->type());

    net::Command cancel;
    cancel.type = net::CommandType::Cancel;
    cancel.actor = _trask->id();
    ASSERT_EQ(net::CommandReject::None, validateCoopCommand(*_game, cancel, _trask->id(), targets));
    executeCoopCommand(*_game, cancel, targets);
    EXPECT_TRUE(_trask->actions().empty());
}

namespace {

/** The test plays the client end of a loopback link with raw messages. */
struct RawClient {
    std::unique_ptr<net::ITransport> transport;
    net::ConnectionId connection {0};
    std::vector<std::vector<uint8_t>> inbox;

    void poll() {
        std::vector<net::TransportEvent> events;
        transport->poll(events);
        for (auto &event : events) {
            if (event.type == net::TransportEventType::Connected) {
                connection = event.connection;
            } else if (event.type == net::TransportEventType::Message) {
                inbox.push_back(std::move(event.data));
            } else {
                inbox.push_back({0});
            }
        }
    }

    template <class T>
    void send(const T &message) { transport->send(connection, net::encode(message), net::SendMode::Reliable); }

    template <class T>
    std::vector<T> take(net::MessageType type) {
        std::vector<T> result;
        for (auto &bytes : inbox) {
            if (!bytes.empty() && bytes[0] == static_cast<uint8_t>(type)) {
                T message;
                if (net::decode(bytes, message)) {
                    result.push_back(message);
                }
            }
        }
        return result;
    }
};

} // namespace

class CoopSessionTest : public CoopNetTest {
protected:
    void SetUp() override {
        CoopNetTest::SetUp();
        auto [host, client] = net::createLoopbackPair();
        _client.transport = std::move(client);
        CoopConfig config;
        config.role = CoopRole::Host;
        config.build = "build-A";
        config.k1 = {true, 1, 2, 3};
        _session = std::make_shared<CoopSession>(*_game, config, std::move(host));
        _session->pollNetwork();
        _client.poll();
    }

    net::Hello hello() {
        net::Hello message;
        message.build = "build-A";
        message.mode = "story";
        message.playerName = "Guest";
        message.k1 = {true, 1, 2, 3};
        return message;
    }

    void exchange() {
        _session->pollNetwork();
        _client.poll();
    }

    void tick() {
        _session->beforeTick();
        _session->afterTick();
        _client.poll();
    }

    RawClient _client;
    std::shared_ptr<CoopSession> _session;
};

TEST_F(CoopSessionTest, handshake_rejects_other_builds_files_and_modes) {
    auto message = hello();
    message.k1.tlk = 99;
    _client.send(message);
    exchange();
    auto rejects = _client.take<net::Reject>(net::MessageType::Reject);
    ASSERT_EQ(1u, rejects.size());
    EXPECT_EQ(net::RejectReason::FilesMismatchK1, rejects[0].reason);
    EXPECT_NE(std::string::npos, rejects[0].detail.find("tlk"));
}

TEST_F(CoopSessionTest, handshake_rejects_a_different_build) {
    auto message = hello();
    message.build = "build-B";
    _client.send(message);
    exchange();
    auto rejects = _client.take<net::Reject>(net::MessageType::Reject);
    ASSERT_EQ(1u, rejects.size());
    EXPECT_EQ(net::RejectReason::BuildMismatch, rejects[0].reason);
}

TEST_F(CoopSessionTest, handshake_rejects_free_mode_and_k2_mismatch) {
    auto message = hello();
    message.mode = "free";
    _client.send(message);
    exchange();
    auto rejects = _client.take<net::Reject>(net::MessageType::Reject);
    ASSERT_EQ(1u, rejects.size());
    EXPECT_EQ(net::RejectReason::ModeMismatch, rejects[0].reason);
}

TEST_F(CoopSessionTest, a_slot_waits_for_a_companion_then_commands_reach_the_host) {
    _client.send(hello());
    exchange();
    ASSERT_EQ(1u, _client.take<net::Welcome>(net::MessageType::Welcome).size());
    net::SlotRequest request;
    _client.send(request);
    exchange();
    auto slots = _client.take<net::SlotAssign>(net::MessageType::SlotAssign);
    ASSERT_EQ(1u, slots.size());
    EXPECT_EQ(net::SlotStatus::Waiting, slots[0].status);

    // Trask joins the party: the next tick hands him to the client.
    traskJoins();
    _client.inbox.clear();
    tick();
    slots = _client.take<net::SlotAssign>(net::MessageType::SlotAssign);
    ASSERT_EQ(1u, slots.size());
    EXPECT_EQ(net::SlotStatus::Assigned, slots[0].status);
    EXPECT_EQ(_trask->id(), slots[0].creatureId);
    EXPECT_EQ("end_trask", slots[0].tag);

    net::Command attack;
    attack.seq = 1;
    attack.type = net::CommandType::Attack;
    attack.actor = _trask->id();
    attack.target = _sith->id();
    _client.send(attack);
    net::Command impostor;
    impostor.seq = 2;
    impostor.type = net::CommandType::MoveTo;
    impostor.actor = _player->id();
    _client.send(impostor);
    _session->pollNetwork();
    EXPECT_TRUE(_trask->actions().empty()) << "commands wait for the next tick";
    _client.inbox.clear();
    tick();
    auto results = _client.take<net::CommandResult>(net::MessageType::CommandResult);
    ASSERT_EQ(2u, results.size());
    EXPECT_TRUE(results[0].accepted);
    EXPECT_EQ(1u, results[0].seq);
    EXPECT_FALSE(results[1].accepted);
    EXPECT_EQ(net::CommandReject::NotControlled, results[1].reason);
    ASSERT_EQ(1u, _trask->actions().size());
    EXPECT_EQ(ActionType::AttackObject, _trask->actions().front()->type());
    EXPECT_TRUE(_player->actions().empty());
}

TEST_F(CoopSessionTest, snapshots_start_full_then_carry_only_changes) {
    _client.send(hello());
    exchange();
    _client.inbox.clear();
    tick();
    auto snapshots = _client.take<net::Snapshot>(net::MessageType::Snapshot);
    ASSERT_EQ(1u, snapshots.size());
    EXPECT_TRUE(snapshots[0].full);
    EXPECT_EQ(net::kWorldAllMask, snapshots[0].worldFields);
    std::set<uint32_t> ids;
    for (auto &record : snapshots[0].entities) {
        ids.insert(record.state.id);
        EXPECT_TRUE(record.fields & net::kFieldIdentity);
    }
    for (auto &object : {std::static_pointer_cast<Object>(_player), std::static_pointer_cast<Object>(_trask),
                         std::static_pointer_cast<Object>(_sith), std::static_pointer_cast<Object>(_door)}) {
        EXPECT_TRUE(ids.count(object->id())) << object->tag();
    }
    for (auto &record : snapshots[0].entities) {
        if (record.state.id == _player->id()) {
            EXPECT_EQ(kPlayerLoadKey, record.state.key);
        }
    }

    // Nothing changed: a snapshot still goes out to carry the tick.
    _client.inbox.clear();
    tick();
    snapshots = _client.take<net::Snapshot>(net::MessageType::Snapshot);
    ASSERT_EQ(1u, snapshots.size());
    EXPECT_FALSE(snapshots[0].full);
    EXPECT_TRUE(snapshots[0].entities.empty());
    EXPECT_EQ(0, snapshots[0].worldFields);

    // One creature moves and is hurt: exactly those fields travel.
    _sith->setPosition(glm::vec3(11.0f, 0.0f, 0.0f));
    _sith->setCurrentHitPoints(4);
    _client.inbox.clear();
    tick();
    snapshots = _client.take<net::Snapshot>(net::MessageType::Snapshot);
    ASSERT_EQ(1u, snapshots.size());
    ASSERT_EQ(1u, snapshots[0].entities.size());
    EXPECT_EQ(_sith->id(), snapshots[0].entities[0].state.id);
    EXPECT_EQ(net::kFieldPosition | net::kFieldVitals, snapshots[0].entities[0].fields);
    EXPECT_EQ(11.0f, snapshots[0].entities[0].state.position.x);
    EXPECT_EQ(4, snapshots[0].entities[0].state.hp);

    // It leaves the area: the client is told to drop it.
    _area->destroyObject(*_sith);
    CoopSession::flushDestroyedObjects(*_area); // what Area::update does on the host
    _client.inbox.clear();
    tick();
    snapshots = _client.take<net::Snapshot>(net::MessageType::Snapshot);
    ASSERT_EQ(1u, snapshots.size());
    bool removed = false;
    for (auto &record : snapshots[0].entities) {
        removed |= record.state.id == _sith->id() && record.fields == net::kFieldRemoved;
    }
    EXPECT_TRUE(removed);
}

TEST_F(CoopSessionTest, placeables_built_in_code_travel_by_appearance) {
    // Built in code, as a body bag is: no template.
    auto bag = _game->newPlaceable();
    bag->setTag("Body Bag");
    ASSERT_TRUE(bag->blueprintResRef().empty());
    _area->add(bag);
    _client.send(hello());
    exchange();
    _client.inbox.clear();
    tick();
    auto snapshots = _client.take<net::Snapshot>(net::MessageType::Snapshot);
    ASSERT_EQ(1u, snapshots.size());
    bool found = false;
    for (auto &record : snapshots[0].entities) {
        if (record.state.id == bag->id()) {
            found = true;
            EXPECT_EQ(std::string(kAppearancePrefix) + std::to_string(bag->appearance()), record.state.resref);
        }
    }
    EXPECT_TRUE(found);
}

TEST_F(CoopSessionTest, malformed_traffic_gets_a_client_kicked) {
    _client.send(hello());
    exchange();
    for (int i = 0; i < 8; ++i) {
        _client.transport->send(_client.connection, {static_cast<uint8_t>(net::MessageType::Snapshot), 1, 2}, net::SendMode::Reliable);
    }
    exchange();
    auto rejects = _client.take<net::Reject>(net::MessageType::Reject);
    ASSERT_EQ(1u, rejects.size());
    EXPECT_EQ(net::RejectReason::Kicked, rejects[0].reason);
    _session->pollNetwork(); // the close lands on the next poll
    auto status = _session->statusJson();
    EXPECT_EQ(0u, status.at("clients").as_array().size());
}

TEST_F(CoopSessionTest, a_client_session_suppresses_scripts) {
    auto [host, client] = net::createLoopbackPair();
    CoopConfig config;
    config.role = CoopRole::Client;
    auto game = std::make_unique<Game>(GameID::KotOR, std::filesystem::path {}, _engine.options(), _engine.services(), _console);
    game->initLocalServices();
    ASSERT_FALSE(game->scriptRunner().isSuppressed());
    CoopSession session(*game, config, std::move(client));
    EXPECT_TRUE(game->scriptRunner().isSuppressed());
    EXPECT_EQ(-1, game->scriptRunner().run("k_any_script"));
}
