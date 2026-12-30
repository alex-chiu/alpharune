// Radiance Bomb gear token (RAD-T02, CR 187.12): Deploy, and Deathknell
// "Deal 2 to an enemy unit here and kill all other Bombs you control here."

#include "tests/cards/card_test_fixture.h"

#include "cards/card_helpers.h"
#include "core/game_state.h"
#include "engine/effect_executor.h"
#include "engine/game_engine.h"

namespace riftbound::test::bomb_token {

constexpr CardDefId kBomb = kBombGearCardDefId;
constexpr CardDefId kScorcher = 1;   // Blazing Scorcher, 5 Might
constexpr CardDefId kJax = 377;      // Jax, Unmatched — must stay registered as-is

class BombTokenTest : public CardTestFixture {
protected:
    void SetUp() override {
        CardTestFixture::SetUp();
        state.turn.phase = TurnPhase::MainPhase;
        state.turn.turn_player = P1;
        state.turn.ns_state = NeutralShowdownState::Neutral;
        state.turn.oc_state = OpenClosedState::Open;
    }

    GameObjectId playBomb(PlayerId controller, int battlefield) {
        GameObjectId id = kInvalidId;
        withEngine([&](GameEngine& e) {
            KeywordSet kws;
            kws.set(Keyword::Deploy);
            kws.set(Keyword::Deathknell);
            id = e.testHook_executor().createToken(
                controller, CardType::Gear, "Bomb", 0, {"Bomb"}, kws,
                BattlefieldLocation{BattlefieldId::fromRaw(battlefield)},
                false, {}, kBomb);
        });
        return id;
    }

    bool onBoard(GameObjectId id) const {
        return state.objectExists(id) && state.getObject(id).location.has_value();
    }
};

TEST_F(BombTokenTest, CardMatchesThePrintedToken) {
    ASSERT_TRUE(card_registry.has(kBomb));
    const auto& def = card_db.get(kBomb);
    EXPECT_EQ(def.name, "Bomb");
    EXPECT_EQ(def.public_code, "RAD-T02");
    EXPECT_EQ(def.card_type, CardType::Gear);
    EXPECT_EQ(def.super_type, SuperType::Token);
    EXPECT_TRUE(def.isTokenCard());
    EXPECT_TRUE(def.domains.empty());
    EXPECT_TRUE(def.hasTag("Bomb"));
    EXPECT_TRUE(def.keywords.has(Keyword::Deploy));
    EXPECT_TRUE(def.keywords.has(Keyword::Deathknell));
    EXPECT_NE(def.ability_text.find("[Deploy]"), std::string::npos);
    EXPECT_NE(def.ability_text.find("Deal 2 to an enemy unit here"), std::string::npos);
    EXPECT_NE(def.ability_text.find("kill all other Bombs you control here"),
              std::string::npos);
}

TEST_F(BombTokenTest, JaxUnmatchedIsUnchanged) {
    ASSERT_TRUE(card_registry.has(kJax));
    const auto& def = card_db.get(kJax);
    EXPECT_EQ(def.name, "Jax, Unmatched");
    EXPECT_EQ(def.card_type, CardType::Unit);
}

TEST_F(BombTokenTest, CreatedOnlyAtABattlefieldAndStaysThere) {
    GameObjectId at_bf = kInvalidId;
    GameObjectId at_base = kInvalidId;
    withEngine([&](GameEngine& e) {
        at_bf = e.testHook_executor().createToken(
            P1, CardType::Gear, "Bomb", 0, {}, KeywordSet{},
            BattlefieldLocation{BattlefieldId::fromRaw(0)}, false, {}, kBomb);
        at_base = e.testHook_executor().createToken(
            P1, CardType::Gear, "Bomb", 0, {}, KeywordSet{},
            BaseLocation{P1}, false, {}, kBomb);
        e.testHook_cleanup();
    });
    EXPECT_EQ(at_base, kInvalidId);
    ASSERT_NE(at_bf, kInvalidId);
    ASSERT_TRUE(onBoard(at_bf));
    EXPECT_TRUE(state.getObject(at_bf).isAtBattlefield());
    EXPECT_TRUE(state.getObject(at_bf).hasKeyword(Keyword::Deploy));
    EXPECT_TRUE(state.getObject(at_bf).hasKeyword(Keyword::Deathknell));
    EXPECT_EQ(state.getObject(at_bf).card_def_id, kBomb);
}

TEST_F(BombTokenTest, DeathknellDealsTwoToAnEnemyHere) {
    auto bomb = playBomb(P1, 0);
    auto enemy = addUnit(P2, kScorcher, 0, 0);
    EnginePathAgent a1, a2;
    resolveThroughEngine([&](EffectExecutor& exec, GameState&) { exec.killObject(bomb); },
                         &a1, &a2);
    EXPECT_FALSE(onBoard(bomb));
    ASSERT_TRUE(onBoard(enemy));
    EXPECT_EQ(state.getObject(enemy).damage_marked, 2);
}

TEST_F(BombTokenTest, DeathknellKillsOtherFriendlyBombsHereAndTheyExplode) {
    auto first = playBomb(P1, 0);
    auto second = playBomb(P1, 0);
    auto elsewhere = playBomb(P1, 1);
    auto enemy_bomb = playBomb(P2, 0);
    auto enemy = addUnit(P2, kScorcher, 0, 0);
    EnginePathAgent a1, a2;
    resolveThroughEngine([&](EffectExecutor& exec, GameState&) { exec.killObject(first); },
                         &a1, &a2);
    EXPECT_FALSE(onBoard(first));
    EXPECT_FALSE(onBoard(second));
    EXPECT_TRUE(onBoard(elsewhere));
    EXPECT_TRUE(onBoard(enemy_bomb));
    ASSERT_TRUE(onBoard(enemy));
    // Each Bomb's Deathknell deals 2: the first and the one it killed.
    EXPECT_EQ(state.getObject(enemy).damage_marked, 4);
}

TEST_F(BombTokenTest, NoEnemyHereRemovesTheDeathknellAndLeavesOtherBombs) {
    auto first = playBomb(P1, 0);
    auto second = playBomb(P1, 0);
    EnginePathAgent a1, a2;
    resolveThroughEngine([&](EffectExecutor& exec, GameState&) { exec.killObject(first); },
                         &a1, &a2);
    EXPECT_FALSE(onBoard(first));
    EXPECT_TRUE(onBoard(second));
}

TEST_F(BombTokenTest, OpponentHoldKillsTheBombAndItsDeathknellFires) {
    auto bomb = playBomb(P1, 0);
    auto enemy = addUnit(P2, kScorcher, 0, 0);
    state.battlefields[0].controller = P2;
    EnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        e.testHook_scoreHold(P2, BattlefieldId::fromRaw(0));
        settleLikeTheEngine(e);
    }, &a1, &a2);
    EXPECT_FALSE(onBoard(bomb));
    ASSERT_TRUE(onBoard(enemy));
    EXPECT_EQ(state.getObject(enemy).damage_marked, 2);
}

TEST_F(BombTokenTest, KilledTokenCeasesToExist) {
    auto bomb = playBomb(P1, 0);
    auto enemy = addUnit(P2, kScorcher, 0, 0);
    EnginePathAgent a1, a2;
    resolveThroughEngine([&](EffectExecutor& exec, GameState&) { exec.killObject(bomb); },
                         &a1, &a2);
    EXPECT_FALSE(onBoard(bomb));
    EXPECT_EQ(state.getObject(bomb).zone, ZoneType::Banishment);
    EXPECT_TRUE(state.player(P1).trash.empty());
    (void)enemy;
}

}  // namespace riftbound::test::bomb_token
