/*
 * Copyright (c) 2026 The reone project contributors
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "reone/graphics/options.h"
#include "reone/graphics/walkmesh.h"
#include "reone/scene/collision.h"
#include "reone/scene/graph.h"
#include "reone/scene/node/walkmesh.h"

#include "../fixtures/audio.h"
#include "../fixtures/graphics.h"
#include "../fixtures/resource.h"
#include "../fixtures/scene.h"

using namespace reone;
using namespace reone::audio;
using namespace reone::graphics;
using namespace reone::resource;
using namespace reone::scene;
using testing::NiceMock;

namespace {
class WalkmeshUser : public IUser {
};
} // namespace

TEST(SceneWalk, should_test_a_distant_object_walkmesh_whose_geometry_reaches_the_walk) {
    GraphicsOptions options;
    NiceMock<MockRenderPipelineFactory> pipelineFactory;
    TestGraphicsModule graphicsModule;
    graphicsModule.init();
    TestAudioModule audioModule;
    audioModule.init();
    TestResourceModule resourceModule;
    resourceModule.init();

    auto walkmesh = std::make_shared<Walkmesh>();
    walkmesh->vertices = {
        {12.0f, -1.0f, -1.0f},
        {12.0f, 1.0f, -1.0f},
        {12.0f, 1.0f, 1.0f},
        {12.0f, -1.0f, -1.0f},
        {12.0f, 1.0f, 1.0f},
        {12.0f, -1.0f, 1.0f},
    };
    walkmesh->faces = {{0, 2, 1}, {3, 5, 4}};
    walkmesh->normals = {{-1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};
    walkmesh->materials = {0, 0};

    SceneGraph graph(
        "test",
        pipelineFactory,
        options,
        graphicsModule.services(),
        audioModule.services(),
        resourceModule.services());
    auto node = std::make_shared<WalkmeshSceneNode>(
        walkmesh,
        graph,
        graphicsModule.services(),
        audioModule.services(),
        resourceModule.services());
    ASSERT_FALSE(node->aabb().isDegenerate());
    WalkmeshUser user;
    node->setUser(user);
    graph.addRoot(node);
    graph.setWalkcheckSurfaces({0});

    Collision collision;
    EXPECT_TRUE(graph.testWalk({10.0f, 0.0f, 0.0f}, {14.0f, 0.0f, 0.0f}, nullptr, collision));
    EXPECT_NEAR(12.0f, collision.intersection.x, 1e-5f);
}

TEST(SceneWalk, a_point_where_two_rooms_meet_lies_in_the_room_whose_face_there_is_walkable) {
    // given: a room of unwalkable ground (material 7) from x = 0 to 1, listed
    // first, and a walkable room (material 1) from x = 1 to 2, both level at
    // height 3 and meeting along x = 1
    GraphicsOptions options;
    NiceMock<MockRenderPipelineFactory> pipelineFactory;
    TestGraphicsModule graphicsModule;
    graphicsModule.init();
    TestAudioModule audioModule;
    audioModule.init();
    TestResourceModule resourceModule;
    resourceModule.init();

    const auto makeRoom = [](Walkmesh &walkmesh, float x0, float x1, uint32_t material) {
        walkmesh.vertices = {{x0, 0.0f, 3.0f}, {x1, 0.0f, 3.0f}, {x1, 2.0f, 3.0f}, {x0, 2.0f, 3.0f}};
        walkmesh.faces = {{0, 1, 2}, {0, 2, 3}};
        walkmesh.normals = {{0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}};
        walkmesh.materials = {material, material};
    };
    Walkmesh blocked;
    makeRoom(blocked, 0.0f, 1.0f, 7);
    Walkmesh open;
    makeRoom(open, 1.0f, 2.0f, 1);
    SceneGraph graph(
        "test",
        pipelineFactory,
        options,
        graphicsModule.services(),
        audioModule.services(),
        resourceModule.services());
    std::vector<std::shared_ptr<WalkmeshSceneNode>> rooms;
    for (auto *walkmesh : {&blocked, &open}) {
        auto node = std::make_shared<WalkmeshSceneNode>(
            std::shared_ptr<Walkmesh>(std::shared_ptr<void>(), walkmesh),
            graph,
            graphicsModule.services(),
            audioModule.services(),
            resourceModule.services());
        graph.addRoot(node);
        rooms.push_back(node);
    }
    graph.setWalkcheckSurfaces({1, 7});
    graph.setWalkableSurfaces({1});
    graph.setRoomWalkmeshes(rooms);

    // when
    const auto onEdge = graph.findRoomWalkmesh({1.0f, 0.5f, 0.0f});
    const auto inBlocked = graph.findRoomWalkmesh({0.5f, 1.5f, 0.0f});
    const auto inOpen = graph.findRoomWalkmesh({1.5f, 0.5f, 0.0f});

    // then: the shared edge is in the walkable room, as is the walkable face
    // there; each room keeps its own inside
    EXPECT_EQ(rooms[1], onEdge);
    ASSERT_TRUE(onEdge);
    const auto face = graph.findRoomFace(*onEdge, {1.0f, 0.5f, 0.0f}, RoomFaceProbe::Locating);
    ASSERT_TRUE(face.has_value());
    EXPECT_EQ(1u, face->material);
    EXPECT_NEAR(3.0f, face->height, 1e-5f);
    EXPECT_EQ(rooms[0], inBlocked);
    EXPECT_EQ(rooms[1], inOpen);
}
