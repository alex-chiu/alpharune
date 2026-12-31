/// Radiance C4: the eight printed Disarm units and Clanging Sentry.

#include "tests/cards/card_test_fixture.h"

#include "cards/card.h"
#include "core/game_state.h"
#include "engine/effect_executor.h"
#include "engine/game_engine.h"

#include <gtest/gtest.h>

#include <algorithm>

namespace riftbound::test::radiance_c4 {
namespace {

constexpr CardDefId kAhriConfident = 993;
constexpr CardDefId kMysteriousChronomancer = 1005;
constexpr CardDefId kTrinketPeddler = 1009;
constexpr CardDefId kClangingSentry = 1010;
constexpr CardDefId kKaiSaRebel = 1018;
constexpr CardDefId kSeraphineInspiring = 1020;
constexpr CardDefId kDisposalExpert = 1048;
constexpr CardDefId kSirenOfTheShallows = 1052;
constexpr CardDefId kEvelynnInControl = 1064;
constexpr CardDefId kCleave = 4;          // [Action], not [Reaction]
constexpr CardDefId kLeonaZealot = 79;
constexpr CardDefId kVanilla = 1;

using RadianceC4Test = CardTestFixture;

bool offersCard(const std::vector<Intent>& actions, GameObjectId card) {
    return std::any_of(actions.begin(), actions.end(),
                       [&](const Intent& i) { return i.card == card; });
}

TEST_F(RadianceC4Test, RegistryMatchesPrintedCards) {
    const auto& ahri = card_db.get(kAhriConfident);
    EXPECT_EQ(ahri.name, "Ahri, Confident");
    EXPECT_EQ(ahri.energy_cost, 4);
    EXPECT_EQ(ahri.power_cost, 1);
    EXPECT_EQ(ahri.might, 4);
    EXPECT_TRUE(ahri.keywords.has(Keyword::Disarm));
    EXPECT_EQ(ahri.disarm_value, 1);

    const auto& sentry = card_db.get(kClangingSentry);
    EXPECT_EQ(sentry.name, "Clanging Sentry");
    EXPECT_FALSE(sentry.keywords.has(Keyword::Disarm));
    EXPECT_TRUE(sentry.hasTag("Mech"));

    const auto& expert = card_db.get(kDisposalExpert);
    EXPECT_EQ(expert.domains.size(), 1u);
    EXPECT_EQ(expert.domains.front(), Domain::Chaos);
    EXPECT_EQ(expert.disarm_value, 2);

    const auto& siren = card_db.get(kSirenOfTheShallows);
    EXPECT_EQ(siren.card_type, CardType::Unit);
    EXPECT_TRUE(siren.keywords.has(Keyword::Disarm));
    EXPECT_TRUE(siren.keywords.has(Keyword::Ganking));

    EXPECT_NE(card_registry.get(kAhriConfident), nullptr);
    EXPECT_NE(card_registry.get(kMysteriousChronomancer), nullptr);
    EXPECT_NE(card_registry.get(kTrinketPeddler), nullptr);
    EXPECT_NE(card_registry.get(kClangingSentry), nullptr);
    EXPECT_NE(card_registry.get(kKaiSaRebel), nullptr);
    EXPECT_NE(card_registry.get(kSeraphineInspiring), nullptr);
    EXPECT_NE(card_registry.get(kDisposalExpert), nullptr);
    EXPECT_NE(card_registry.get(kSirenOfTheShallows), nullptr);
    EXPECT_NE(card_registry.get(kEvelynnInControl), nullptr);
}

TEST_F(RadianceC4Test, TrinketPeddlerDisarmGivesMinusOne) {
    auto attacker = addUnit(P1, kTrinketPeddler, 0, 0);
    auto enemy = addUnit(P2, kVanilla, 4, 0);
    state.battlefields[0].combat_in_progress = true;
    state.battlefields[0].attacker = P1;
    state.battlefields[0].defender = P2;
    EnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
        e.testHook_runChain();
        e.testHook_cleanup();
    }, &a1, &a2);
    EXPECT_EQ(state.getObject(attacker).disarm_value, 1);
    EXPECT_EQ(state.getObject(enemy).current_might, 3);
}

TEST_F(RadianceC4Test, ChronomancerPredictsAndDisarmsForTwo) {
    addToDeck(P1, kVanilla);
    addToDeck(P1, kVanilla);
    auto chrono = addToHand(P1, kMysteriousChronomancer);
    EnginePathAgent a1, a2;
    playThroughEngine(chrono, &a1, std::nullopt, &a2);
    EXPECT_EQ(deckSize(P1), 2);

    auto enemy = addUnit(P2, kVanilla, 4, 0);
    state.getObject(chrono).zone = ZoneType::BattlefieldZone;
    state.getObject(chrono).location = BattlefieldLocation{BattlefieldId::fromRaw(0)};
    state.battlefields[0].combat_in_progress = true;
    state.battlefields[0].attacker = P1;
    state.battlefields[0].defender = P2;
    withEngine([&](GameEngine& e) {
        events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
        e.testHook_runChain();
        e.testHook_cleanup();
    }, &a1, &a2);
    EXPECT_EQ(state.getObject(enemy).current_might, 2);
}

TEST_F(RadianceC4Test, TwoClangingSentriesGiveDisarmTwo) {
    // One attacker, two Sentries: the grants stack, so Disarm 2.
    auto mech = addUnit(P1, kClangingSentry, 0, 0);
    addUnit(P1, kClangingSentry, 0, -1);
    auto enemy = addUnit(P2, kVanilla, 4, 0);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_TRUE(state.getObject(mech).hasKeyword(Keyword::Disarm));

    state.battlefields[0].combat_in_progress = true;
    state.battlefields[0].attacker = P1;
    state.battlefields[0].defender = P2;
    EnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
        e.testHook_runChain();
        e.testHook_cleanup();
    }, &a1, &a2);
    EXPECT_EQ(state.getObject(enemy).current_might, 2);
}

TEST_F(RadianceC4Test, DisposalExpertEntersReadyOnlyWithNoOtherUnits) {
    auto alone = addToHand(P1, kDisposalExpert);
    playThroughEngine(alone);
    EXPECT_FALSE(state.getObject(alone).is_exhausted);

    addUnit(P1, kVanilla, 2, -1);
    auto second = addToHand(P1, kDisposalExpert);
    playThroughEngine(second);
    EXPECT_TRUE(state.getObject(second).is_exhausted);
}

TEST_F(RadianceC4Test, SirenHasDisarmAndGanking) {
    auto siren = addUnit(P1, kSirenOfTheShallows, 0, 0);
    EXPECT_TRUE(state.getObject(siren).hasKeyword(Keyword::Disarm));
    EXPECT_TRUE(state.getObject(siren).hasKeyword(Keyword::Ganking));
}

TEST_F(RadianceC4Test, AhriGainsMightWhenDisarmReducesAnEnemyHere) {
    auto ahri = addUnit(P1, kAhriConfident, 0, 0);
    auto enemy = addUnit(P2, kVanilla, 4, 0);
    state.battlefields[0].combat_in_progress = true;
    state.battlefields[0].attacker = P1;
    state.battlefields[0].defender = P2;
    EnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
        e.testHook_runChain();
        e.testHook_cleanup();
        e.testHook_runChain();
    }, &a1, &a2);
    EXPECT_EQ(state.getObject(enemy).current_might, 3);
    EXPECT_EQ(state.getObject(ahri).current_might, 5);
}

TEST_F(RadianceC4Test, AhriTriggersOnLeonaMightReduction) {
    // Leona reduces a stunned enemy. Ahri's controller is the one who reduced,
    // so Ahri is on Leona's side.
    auto stunned = addUnit(P1, kVanilla, 4, 0);
    state.getObject(stunned).is_stunned = true;
    addUnit(P2, kLeonaZealot, 0, 0);
    auto ahri = addUnit(P2, kAhriConfident, 0, 0);
    withEngine([&](GameEngine& e) {
        e.testHook_cleanup();
        e.testHook_runChain();
        e.testHook_cleanup();
    });
    // Leona, Zealot: stunned enemy here has -8 [M], minimum 1.
    EXPECT_EQ(state.getObject(stunned).current_might, 1);
    EXPECT_EQ(state.getObject(ahri).current_might, 5);
}

TEST_F(RadianceC4Test, KaiSaGivesSpellsReactionDuringAShowdown) {
    addUnit(P1, kKaiSaRebel, 0, 0);
    auto cleave = addToHand(P1, kCleave);
    state.player(P1).rune_pool.energy += 1;
    state.turn.oc_state = OpenClosedState::Closed;
    state.turn.priority_holder = P1;

    withEngine([&](GameEngine& e) {
        e.testHook_cleanup();
        EXPECT_FALSE(offersCard(e.testHook_closedStateActions(P1), cleave));
    });

    state.battlefields[0].showdown_in_progress = true;
    state.battlefields[0].controller = P1;
    withEngine([&](GameEngine& e) {
        e.testHook_cleanup();
        EXPECT_TRUE(e.mutableState().player(P1).spells_have_reaction);
        EXPECT_TRUE(offersCard(e.testHook_closedStateActions(P1), cleave));
    });

    // A combat is a showdown for its whole length, including the damage step.
    state.battlefields[0].showdown_in_progress = false;
    state.battlefields[0].combat_in_progress = true;
    state.battlefields[0].combat_phase = CombatPhase::DamageStep;
    withEngine([&](GameEngine& e) {
        e.testHook_cleanup();
        EXPECT_TRUE(e.mutableState().player(P1).spells_have_reaction);
        EXPECT_TRUE(offersCard(e.testHook_closedStateActions(P1), cleave));
    });
}

TEST_F(RadianceC4Test, SeraphineDrawsWhenThreeUnitsExhaustTogether) {
    addUnit(P1, kSeraphineInspiring, 0, -1);
    auto a = addUnit(P1, kVanilla, 2, -1);
    auto b = addUnit(P1, kVanilla, 2, -1);
    auto c = addUnit(P1, kVanilla, 2, -1);
    addToDeck(P1, kVanilla);
    const int hand_before = static_cast<int>(state.player(P1).hand.size());
    AcceptingEnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        {
            ExhaustBatch batch(e.testHook_executor());
            e.testHook_executor().exhaustObject(a);
            e.testHook_executor().exhaustObject(b);
            e.testHook_executor().exhaustObject(c);
        }
        e.testHook_runChain();
    }, &a1, &a2);
    EXPECT_EQ(static_cast<int>(state.player(P1).hand.size()), hand_before + 1);
}

TEST_F(RadianceC4Test, SeraphineDoesNotDrawForTwoExhausts) {
    addUnit(P1, kSeraphineInspiring, 0, -1);
    auto a = addUnit(P1, kVanilla, 2, -1);
    auto b = addUnit(P1, kVanilla, 2, -1);
    addToDeck(P1, kVanilla);
    const int hand_before = static_cast<int>(state.player(P1).hand.size());
    AcceptingEnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        {
            ExhaustBatch batch(e.testHook_executor());
            e.testHook_executor().exhaustObject(a);
            e.testHook_executor().exhaustObject(b);
        }
        e.testHook_runChain();
    }, &a1, &a2);
    EXPECT_EQ(static_cast<int>(state.player(P1).hand.size()), hand_before);
}

TEST_F(RadianceC4Test, EvelynnScoresOnHoldWithAFacedownCardHere) {
    auto eve = addUnit(P1, kEvelynnInControl, 0, 0);
    state.battlefields[0].controller = P1;
    auto hidden = state.createObject();
    auto& card = state.getObject(hidden);
    card.owner = card.controller = P1;
    card.card_def_id = kVanilla;
    card.card_type = CardType::Unit;
    card.name = "Hidden";
    card.is_hidden = true;
    card.zone = ZoneType::FacedownZone;
    state.battlefields[0].facedown.push_back(hidden);

    withEngine([&](GameEngine& e) {
        e.testHook_scoreHold(P1, BattlefieldId::fromRaw(0));
        e.testHook_runChain();
    });
    // The hold itself scores 1; Evelynn's ability scores 1 more.
    EXPECT_EQ(state.player(P1).score, 2);
    (void)eve;
}

TEST_F(RadianceC4Test, EvelynnDoesNotScoreWithoutAFacedownCard) {
    addUnit(P1, kEvelynnInControl, 0, 0);
    state.battlefields[0].controller = P1;
    withEngine([&](GameEngine& e) {
        e.testHook_scoreHold(P1, BattlefieldId::fromRaw(0));
        e.testHook_runChain();
    });
    // Only the hold's point: no facedown card here.
    EXPECT_EQ(state.player(P1).score, 1);
}

}  // namespace
}  // namespace riftbound::test::radiance_c4
