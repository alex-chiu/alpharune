/// Radiance C9: the eight legends. Official printed text, 2026-12-30.
/// Lady of Clockwork is C11 and is not registered here.

#include <gtest/gtest.h>

#include "card_test_fixture.h"
#include "cards/card_helpers.h"
#include "core/intent.h"
#include "engine/game_engine.h"

#include <algorithm>
#include <optional>

namespace riftbound::test::radiance_c9 {

constexpr CardDefId kBoy = 1094;
constexpr CardDefId kHexplosives = 1096;
constexpr CardDefId kIron = 1098;
constexpr CardDefId kPride = 1102;
constexpr CardDefId kExile = 1104;
constexpr CardDefId kStarry = 1106;
constexpr CardDefId kAgony = 1108;
constexpr CardDefId kExemplar = 1110;
constexpr CardDefId kFae = 97;       // unit, [2][A], [Hidden]
constexpr CardDefId kPakaa = 135;    // unit, [3], [Hidden]
constexpr CardDefId kLeeSin = 78;    // unit, Shield 1
constexpr CardDefId kCleave = 4;     // spell, [1]
constexpr CardDefId kBanner = 957;   // gear with [Deploy]

class RadianceC9 : public CardTestFixture {
protected:
    GameObjectId addLegend(PlayerId owner, CardDefId def_id) {
        auto id = state.createObject();
        auto& l = state.getObject(id);
        l.owner = l.controller = owner;
        l.card_def_id = def_id;
        const auto& def = card_db.get(def_id);
        l.name = def.name;
        l.card_type = def.card_type;
        l.domains = def.domains;
        l.tags = def.tags;
        l.zone = ZoneType::LegendZone;
        state.player(owner).legend_zone = id;
        return id;
    }

    void hideAt(GameObjectId card, int bf) {
        auto& hand = state.player(state.getObject(card).owner).hand;
        hand.erase(std::remove(hand.begin(), hand.end(), card), hand.end());
        auto& o = state.getObject(card);
        o.zone = ZoneType::FacedownZone;
        o.is_hidden = true;
        o.hidden_at = BattlefieldId::fromRaw(bf);
        o.hidden_on_turn = state.turn.turn_number - 1;
        state.battlefields[bf].facedown.push_back(card);
    }

    void activate(GameObjectId source, AgentInterface* agent = nullptr, int index = 0) {
        Intent act;
        act.type = IntentType::ActivateAbility;
        act.player = state.getObject(source).controller;
        act.ability_source = source;
        act.ability_index = index;
        withEngineDefaultTurn([&](GameEngine& e) {
            e.testHook_executeIntent(act);
            settleLikeTheEngine(e);
        }, agent, nullptr, act.player);
    }

    int bombsOnBoard(PlayerId controller) const {
        int n = 0;
        for (const auto& [id, obj] : state.objects.onBoard())
            if (obj.controller == controller && isBombToken(obj) && obj.location.has_value())
                ++n;
        return n;
    }
};

TEST_F(RadianceC9, RegistryMatchesPrintedLegends) {
    EXPECT_EQ(card_db.get(kBoy).name, "Boy Who Shattered Time");
    EXPECT_EQ(card_db.get(kHexplosives).name, "Hexplosives Expert");
    EXPECT_EQ(card_db.get(kIron).name, "Iron Revenant");
    EXPECT_EQ(card_db.get(kPride).name, "Pride of Nazumah");
    EXPECT_EQ(card_db.get(kExile).name, "The Exile");
    EXPECT_EQ(card_db.get(kStarry).name, "Starry-Eyed Songstress");
    EXPECT_EQ(card_db.get(kAgony).name, "Agony's Embrace");
    EXPECT_EQ(card_db.get(kExemplar).name, "Exemplar of Demacia");
    EXPECT_EQ(card_registry.get(1095), nullptr);
}

TEST_F(RadianceC9, BoyDiscountsTheNextUnitAndKillsItAtEndOfTurn) {
    auto boy = addLegend(P1, kBoy);
    state.getObject(boy).empowered = 1;
    state.player(P1).rune_pool.energy = 0;
    activate(boy, nullptr, 0);
    EXPECT_FALSE(state.getObject(boy).isEmpowered());
    EXPECT_EQ(state.player(P1).next_units_killed_at_end_of_turn, 1);

    auto fae = addToHand(P1, kFae);
    playThroughEngine(fae, nullptr, std::nullopt, nullptr, /*fund=*/false);
    ASSERT_TRUE(state.getObject(fae).location.has_value());
    EXPECT_EQ(state.player(P1).next_units_killed_at_end_of_turn, 0);

    EnginePathAgent agent;
    withEngine([&](GameEngine& e) {
        e.testHook_endingStep();
        settleLikeTheEngine(e);
    }, &agent);
    EXPECT_FALSE(state.getObject(fae).location.has_value());
}

TEST_F(RadianceC9, HexplosivesPlaysABombToABattlefield) {
    auto legend = addLegend(P1, kHexplosives);
    state.player(P1).rune_pool.energy = 1;
    state.player(P1).rune_pool.universal_power = 1;
    EnginePathAgent agent;
    activate(legend, &agent);
    EXPECT_EQ(bombsOnBoard(P1), 1);
    EXPECT_TRUE(state.getObject(legend).is_exhausted);
}

TEST_F(RadianceC9, IronRevenantPowerPaysForAUnit) {
    auto legend = addLegend(P1, kIron);
    auto dead = addUnit(P1, kPakaa, 3);
    state.getObject(dead).location = std::nullopt;
    state.getObject(dead).zone = ZoneType::Trash;
    state.player(P1).trash.push_back(dead);

    EnginePathAgent agent;
    activate(legend, &agent);
    EXPECT_EQ(state.player(P1).rune_pool.unit_play_power, 1);
    EXPECT_EQ(state.getObject(dead).zone, ZoneType::Banishment);

    auto fae = addToHand(P1, kFae);
    state.player(P1).rune_pool.energy = 2;
    playThroughEngine(fae, nullptr, std::nullopt, nullptr, /*fund=*/false);
    EXPECT_TRUE(state.getObject(fae).location.has_value());
    EXPECT_EQ(state.player(P1).rune_pool.unit_play_power, 0);

    // Radiance FAQ 2026-10-26: this Power cannot pay to play a gear
    // (Meticulous Restorationist is a gear).
    auto gear = addToHand(P1, kBanner);
    state.player(P1).rune_pool.unit_play_power = 1;
    state.player(P1).rune_pool.energy = 2;
    bool gear_offered = false;
    withEngine([&](GameEngine& e) {
        for (const auto& i : e.generateLegalActions())
            if (i.card == gear) gear_offered = true;
    });
    EXPECT_FALSE(gear_offered);
    EXPECT_EQ(state.player(P1).rune_pool.unit_play_power, 1);
    EXPECT_TRUE(std::find(state.player(P1).hand.begin(), state.player(P1).hand.end(), gear) !=
                state.player(P1).hand.end());
}

TEST_F(RadianceC9, PrideGivesAssaultEqualToShield) {
    auto legend = addLegend(P1, kPride);
    auto lee = addUnit(P1, kLeeSin, 5, 0);
    state.battlefields[0].controller = P1;
    state.player(P1).rune_pool.energy = 1;
    EnginePathAgent agent(EnginePathAgent::choosing(lee));
    activate(legend, &agent);
    EXPECT_EQ(state.getObject(lee).card_counters["__assault_eq_shield"], 1);

    withEngine([&](GameEngine& e) {
        settleLikeTheEngine(e);
    });
    state.getObject(lee).combat_designation = CombatDesignation::Attacker;
    state.getObject(lee).recomputeMight();
    EXPECT_GE(state.getObject(lee).assault_value, 1);
    EXPECT_EQ(state.getObject(lee).current_might, state.getObject(lee).base_might + 1);
}

TEST_F(RadianceC9, ExileUnitsEnterReadyAtAControlledBattlefield) {
    addLegend(P1, kExile);
    addUnit(P1, kInvalidId, 2, 0);
    state.battlefields[0].controller = P1;
    withEngine([&](GameEngine& e) { settleLikeTheEngine(e); });

    auto ready_play = addToHand(P1, kPakaa);
    playThroughEngine(ready_play, nullptr, LocationId{BattlefieldLocation{BattlefieldId::fromRaw(0)}});
    EXPECT_FALSE(state.getObject(ready_play).is_exhausted);

    auto base_play = addToHand(P1, kPakaa);
    playThroughEngine(base_play);
    EXPECT_TRUE(state.getObject(base_play).is_exhausted);
}

TEST_F(RadianceC9, StarryEyedReducesASpellByTwo) {
    auto legend = addLegend(P1, kStarry);
    auto a = addUnit(P1, kInvalidId, 1);
    auto b = addUnit(P1, kInvalidId, 1);
    auto c = addUnit(P1, kInvalidId, 1);
    auto spell = addToHand(P1, kCleave);
    auto target = addUnit(P2, kInvalidId, 2);
    state.player(P1).rune_pool.energy = 0;
    EnginePathAgent agent(EnginePathAgent::choosing(target, EnginePathAgent::May::Yes));
    playThroughEngine(spell, &agent, std::nullopt, nullptr, /*fund=*/false);
    EXPECT_TRUE(std::find(state.player(P1).hand.begin(), state.player(P1).hand.end(), spell) ==
                state.player(P1).hand.end());
    EXPECT_TRUE(state.getObject(legend).is_exhausted);
    EXPECT_TRUE(state.getObject(a).is_exhausted);
    EXPECT_TRUE(state.getObject(b).is_exhausted);
    EXPECT_TRUE(state.getObject(c).is_exhausted);
}

TEST_F(RadianceC9, AgonyDrawsWhenACardIsPlayedFromFaceDown) {
    auto legend = addLegend(P1, kAgony);
    addUnit(P1, kInvalidId, 2, 0);
    state.battlefields[0].controller = P1;
    auto hidden = addToHand(P1, kPakaa);
    hideAt(hidden, 0);
    addToDeck(P1, kCleave);
    const int hand_before = static_cast<int>(state.player(P1).hand.size());

    Intent play;
    withEngine([&](GameEngine& e) {
        for (const auto& i : e.generateLegalActions())
            if (i.card == hidden) { play = i; break; }
    });
    ASSERT_EQ(play.card, hidden);
    withEngineDefaultTurn([&](GameEngine& e) {
        e.testHook_executeIntent(play);
        settleLikeTheEngine(e);
    }, nullptr, nullptr, P1);
    EXPECT_EQ(static_cast<int>(state.player(P1).hand.size()), hand_before + 1);
    EXPECT_TRUE(state.getObject(hidden).location.has_value());
    (void)legend;
}

TEST_F(RadianceC9, ExemplarMovesAUnitWhenADeployGearIsPlayed) {
    auto legend = addLegend(P1, kExemplar);
    auto unit = addUnit(P1, kInvalidId, 2);
    addUnit(P1, kInvalidId, 2, 0);
    state.battlefields[0].controller = P1;
    auto banner = addToHand(P1, kBanner);
    state.player(P1).rune_pool.energy = 2;
    state.player(P1).rune_pool.universal_power = 2;
    EnginePathAgent agent(EnginePathAgent::choosing(unit, EnginePathAgent::May::Yes));
    playThroughEngine(banner, &agent, LocationId{BattlefieldLocation{BattlefieldId::fromRaw(0)}},
                      nullptr, /*fund=*/false);
    EXPECT_TRUE(state.getObject(legend).is_exhausted);
    ASSERT_TRUE(state.getObject(unit).battlefieldId().has_value());
    EXPECT_EQ(*state.getObject(unit).battlefieldId(), BattlefieldId::fromRaw(0));
}

}  // namespace riftbound::test::radiance_c9
