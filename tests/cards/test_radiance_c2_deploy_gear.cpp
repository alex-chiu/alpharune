/// Radiance C2: the 13 Deploy gear cards (The Ball is C11 and is not here).
/// Official gallery text, 2026-12-30. Jax, Unmatched is unchanged.

#include <gtest/gtest.h>

#include "card_test_fixture.h"
#include "cards/card_helpers.h"
#include "core/intent.h"
#include "engine/game_engine.h"

#include <algorithm>
#include <variant>

namespace riftbound::test::radiance_c2 {

constexpr CardDefId kBanner = 957;
constexpr CardDefId kDetonation = 972;
constexpr CardDefId kDreamroot = 979;
constexpr CardDefId kHuntingBlind = 999;
constexpr CardDefId kExtractor = 1007;
constexpr CardDefId kGravity = 1017;
constexpr CardDefId kArmory = 1028;
constexpr CardDefId kPortal = 1042;
constexpr CardDefId kGoodStuff = 1061;
constexpr CardDefId kBushwhack = 1063;
constexpr CardDefId kPoster = 1071;
constexpr CardDefId kDockside = 1091;
constexpr CardDefId kStandard = 1111;
constexpr CardDefId kDeathknellUnit = 96;    // Watchful Sentry
constexpr CardDefId kCharm = 43;

class RadianceC2 : public CardTestFixture {};

LocationId at(int bf) { return BattlefieldLocation{BattlefieldId::fromRaw(bf)}; }

TEST_F(RadianceC2, RegistryHasTheThirteenCardsAndNotTheBall) {
    for (CardDefId id : {kBanner, kDetonation, kDreamroot, kHuntingBlind, kExtractor,
                         kGravity, kArmory, kPortal, kGoodStuff, kBushwhack, kPoster,
                         kDockside, kStandard}) {
        const Card* card = card_registry.get(id);
        ASSERT_NE(card, nullptr) << id.raw();
        EXPECT_EQ(card->def().card_type, CardType::Gear);
        EXPECT_TRUE(card->def().keywords.has(Keyword::Deploy));
        EXPECT_EQ(card->def().set_code, "RAD");
    }
    EXPECT_EQ(card_registry.get(CardDefId::fromRaw(1101)), nullptr);   // The Ball is C11
    EXPECT_EQ(card_db.get(kBanner).domains.front(), Domain::Fury);
    EXPECT_EQ(card_db.get(kDetonation).domains.front(), Domain::Fury);
    EXPECT_EQ(card_db.get(kDreamroot).domains.front(), Domain::Calm);
    EXPECT_EQ(card_db.get(kArmory).domains.front(), Domain::Body);
    EXPECT_EQ(card_db.get(kGoodStuff).domains.front(), Domain::Chaos);
    EXPECT_EQ(card_db.get(kBushwhack).domains.front(), Domain::Chaos);
    EXPECT_EQ(card_db.get(kStandard).super_type, SuperType::Signature);
}

TEST_F(RadianceC2, BannerGivesFriendlyUnitsHereAssault) {
    auto banner = addToHand(P1, kBanner);
    auto unit = addUnit(P1, kInvalidId, 2, 0);
    playThroughEngine(banner, nullptr, at(0));
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_TRUE(state.getObject(unit).hasKeyword(Keyword::Assault));
}

TEST_F(RadianceC2, DetonationMayKillAnotherFriendlyToDraw) {
    auto amp = addToHand(P1, kDetonation);
    auto fodder = addUnit(P1, kInvalidId, 1, 0);
    addToDeck(P1, kInvalidId);
    AcceptingEnginePathAgent agent;
    playThroughEngine(amp, &agent, at(0));
    EXPECT_FALSE(state.getObject(fodder).location.has_value());
    EXPECT_EQ(state.player(P1).hand.size(), 1u);
}

TEST_F(RadianceC2, DreamrootDrawsWhenYouWinCombatHere) {
    auto root = addToHand(P1, kDreamroot);
    playThroughEngine(root, nullptr, at(0));
    addToDeck(P1, kInvalidId);
    fireTriggerThroughEngine(root, TriggerType::WhenIWinCombat);
    EXPECT_EQ(state.player(P1).hand.size(), 1u);
}

TEST_F(RadianceC2, HuntingBlindMovesAnEnemyAndGrantsShield) {
    auto blind = addToHand(P1, kHuntingBlind);
    auto mine = addUnit(P1, kInvalidId, 2, 0);
    auto enemy = addUnit(P2, kInvalidId, 2, 1);
    AcceptingEnginePathAgent agent;
    playThroughEngine(blind, &agent, at(0));
    ASSERT_TRUE(state.getObject(enemy).battlefieldId().has_value());
    EXPECT_EQ(state.getObject(enemy).battlefieldId()->raw(), 0);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_TRUE(state.getObject(mine).hasKeyword(Keyword::Shield));
    bool shield_two = false;
    for (const auto& ae : state.getObject(mine).aura_effects)
        if (ae.keyword == Keyword::Shield && ae.keyword_value == 2) shield_two = true;
    EXPECT_TRUE(shield_two);
}

TEST_F(RadianceC2, ExtractorPlaysGoldIfYouControlTheBattlefield) {
    auto gear = addToHand(P1, kExtractor);
    addUnit(P1, kInvalidId, 2, 0);
    playThroughEngine(gear, nullptr, at(0));
    state.battlefields[0].controller = P1;
    fireTriggerThroughEngine(gear, TriggerType::AtEndOfTurn);
    int gold = 0;
    for (const auto& [id, obj] : state.objects.onBoard())
        if (obj.card_def_id == kGoldGearCardDefId && obj.controller == P1) ++gold;
    EXPECT_EQ(gold, 1);
}

TEST_F(RadianceC2, GravityFieldTaxesAnOpponentMoveAndDrawsOnDeath) {
    auto field = addToHand(P1, kGravity);
    addUnit(P1, kInvalidId, 2, 0);
    playThroughEngine(field, nullptr, at(0));
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.battlefields[0].move_here_tax_energy[playerIndex(P2)], 1);
    EXPECT_EQ(state.battlefields[0].move_here_tax_power[playerIndex(P2)], 1);
    EXPECT_EQ(state.battlefields[0].move_here_tax_energy[playerIndex(P1)], 0);

    auto mover = addUnit(P2, kInvalidId, 2);
    state.getObject(mover).is_exhausted = false;
    state.turn.phase = TurnPhase::MainPhase;
    state.turn.turn_player = P2;
    auto movesToZero = [](GameEngine& e, GameObjectId unit) {
        for (const auto& i : e.testHook_mainPhaseActions(P2)) {
            if (i.type != IntentType::StandardMove) continue;
            if (std::find(i.units_to_move.begin(), i.units_to_move.end(), unit) ==
                i.units_to_move.end())
                continue;
            if (i.move_destination.has_value() &&
                std::holds_alternative<BattlefieldLocation>(*i.move_destination) &&
                std::get<BattlefieldLocation>(*i.move_destination).id ==
                    BattlefieldId::fromRaw(0))
                return true;
        }
        return false;
    };
    withEngine([&](GameEngine& e) {
        EXPECT_FALSE(movesToZero(e, mover));
        e.testHook_executeStandardMove(Intent::standardMove(P2, {mover}, at(0)));
    }, nullptr, nullptr, P2);
    EXPECT_FALSE(state.getObject(mover).battlefieldId().has_value());
    EXPECT_FALSE(state.getObject(mover).is_exhausted);

    state.player(P2).rune_pool.energy += 1;
    state.player(P2).rune_pool.universal_power += 1;
    withEngine([&](GameEngine& e) {
        EXPECT_TRUE(movesToZero(e, mover));
        e.testHook_executeStandardMove(Intent::standardMove(P2, {mover}, at(0)));
    }, nullptr, nullptr, P2);
    ASSERT_TRUE(state.getObject(mover).battlefieldId().has_value());
    EXPECT_EQ(state.getObject(mover).battlefieldId()->raw(), 0);
    EXPECT_EQ(state.player(P2).rune_pool.energy, 0);
    EXPECT_EQ(state.player(P2).rune_pool.universal_power, 0);

    addToDeck(P1, kInvalidId);
    withEngine([&](GameEngine& e) { e.testHook_executor().killObject(field); e.testHook_runChain(); });
    EXPECT_EQ(state.player(P1).hand.size(), 1u);
}

TEST_F(RadianceC2, CharmPaysGravityFieldWhenTheCasterIsTheOpponent) {
    auto field = addToHand(P2, kGravity);
    addUnit(P2, kInvalidId, 2, 0);
    playThroughEngine(field, nullptr, at(0));
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    auto victim = addUnit(P2, kInvalidId, 2, 1);
    auto charm = addToHand(P1, kCharm);
    state.player(P1).rune_pool.energy += 1;
    state.player(P1).rune_pool.universal_power += 1;
    // Charm's caster performs the move, so P1 pays the tax (Radiance FAQ).
    EnginePathAgent agent(EnginePathAgent::script(
        {static_cast<int>(victim.raw()), 1, EnginePathAgent::kRest}));
    playThroughEngine(charm, &agent);
    ASSERT_TRUE(state.getObject(victim).battlefieldId().has_value());
    EXPECT_EQ(state.getObject(victim).battlefieldId()->raw(), 0);
    EXPECT_EQ(state.player(P1).rune_pool.energy, 0);
    EXPECT_EQ(state.player(P1).rune_pool.universal_power, 0);
}

TEST_F(RadianceC2, ArmoryBuffsAFriendlyUnit) {
    auto armory = addToHand(P1, kArmory);
    auto unit = addUnit(P1, kInvalidId, 2, 0);
    playThroughEngine(armory, nullptr, at(0));
    EXPECT_GE(state.getObject(unit).buff_count, 1);
}

TEST_F(RadianceC2, PortalReadiesAUnitAndGrantsGanking) {
    auto portal = addToHand(P1, kPortal);
    auto unit = addUnit(P1, kInvalidId, 2, 0);
    state.getObject(unit).is_exhausted = true;
    state.player(P1).rune_pool.universal_power += 1;
    AcceptingEnginePathAgent agent;
    playThroughEngine(portal, &agent, at(0));
    EXPECT_FALSE(state.getObject(unit).is_exhausted);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_TRUE(state.getObject(unit).hasKeyword(Keyword::Ganking));
}

TEST_F(RadianceC2, GoodStuffDiscardsDrawsAndReturnsOnHold) {
    auto gear = addToHand(P1, kGoodStuff);
    addToHand(P1, kInvalidId);
    addToDeck(P1, kInvalidId);
    addToDeck(P1, kInvalidId);
    addToDeck(P1, kInvalidId);
    playThroughEngine(gear, nullptr, at(0));
    EXPECT_EQ(state.player(P1).hand.size(), 3u);
    addUnit(P1, kInvalidId, 2, 0);
    state.battlefields[0].controller = P1;
    withEngine([&](GameEngine& e) {
        e.testHook_scoreHold(P1, BattlefieldId::fromRaw(0));
        settleLikeTheEngine(e);
    });
    EXPECT_EQ(state.getObject(gear).zone, ZoneType::Hand);
}

TEST_F(RadianceC2, BushwhackRaisesHideCapacityWhileYouControlHere) {
    auto trap = addToHand(P1, kBushwhack);
    addUnit(P1, kInvalidId, 2, 0);
    playThroughEngine(trap, nullptr, at(0));
    state.battlefields[0].controller = P1;
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.battlefields[0].facedown_max_occupancy, 2);
}

TEST_F(RadianceC2, ConcertPosterMayPayToPlayARecruit) {
    auto poster = addToHand(P1, kPoster);
    state.player(P1).rune_pool.energy += 1;
    AcceptingEnginePathAgent agent;
    playThroughEngine(poster, &agent, at(0));
    int recruits = 0;
    for (const auto& [id, obj] : state.objects.onBoard())
        if (obj.isUnit() && obj.controller == P1 && obj.name == "Recruit") ++recruits;
    EXPECT_EQ(recruits, 1);
}

TEST_F(RadianceC2, DocksideBanishesThenPlaysTheCardOnHold) {
    auto dock = addToHand(P1, kDockside);
    auto victim = addUnit(P2, 1, 0, 0);   // Annie or whatever id 1 is; a real unit card
    playThroughEngine(dock, nullptr, at(0));
    EXPECT_EQ(state.getObject(victim).zone, ZoneType::Banishment);
    addUnit(P1, kInvalidId, 2, 0);
    state.battlefields[0].controller = P1;
    withEngine([&](GameEngine& e) {
        e.testHook_scoreHold(P1, BattlefieldId::fromRaw(0));
        settleLikeTheEngine(e);
    });
    EXPECT_FALSE(state.getObject(dock).location.has_value());
    EXPECT_TRUE(state.getObject(victim).location.has_value());
}

TEST_F(RadianceC2, StandardBuffsAnAttackerAndMayReturnOnHold) {
    auto standard = addToHand(P1, kStandard);
    auto attacker = addUnit(P1, kInvalidId, 2, 0);
    playThroughEngine(standard, nullptr, at(0));
    fireTriggerThroughEngine(standard, TriggerType::WhenFriendlyUnitsAttackHere, nullptr, attacker);
    EXPECT_EQ(state.getObject(attacker).current_might, 4);
    AcceptingEnginePathAgent agent;
    fireTriggerThroughEngine(standard, TriggerType::WhenYouHoldHere, &agent);
    EXPECT_EQ(state.getObject(standard).zone, ZoneType::Hand);
}

TEST_F(RadianceC2, DetonationRepeatsAFriendlyDeathknellHere) {
    auto amp = addToHand(P1, kDetonation);
    playThroughEngine(amp, nullptr, at(0));
    // Decline the play trigger's optional kill: nothing else is on the board.
    auto sentry = addUnit(P1, kDeathknellUnit, 1, 0);
    withEngine([&](GameEngine& e) {
        e.testHook_cleanup();
        e.testHook_executor().killObject(sentry);
        int deaths = 0;
        for (const auto& item : e.mutableState().chain.items)
            if (item.source == sentry && item.fired_trigger == TriggerType::WhenIDie) ++deaths;
        EXPECT_EQ(deaths, 2);
    });
}

}  // namespace riftbound::test::radiance_c2
