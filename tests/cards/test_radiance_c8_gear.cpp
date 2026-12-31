/// Radiance C8: the twelve remaining non-Deploy gear cards.

#include "tests/cards/card_test_fixture.h"

#include "cards/card.h"
#include "core/game_state.h"
#include "engine/game_engine.h"
#include "engine/effect_executor.h"

#include <gtest/gtest.h>

namespace riftbound::test::radiance_c8 {

constexpr CardDefId kRunebladeAnvil = 967;
constexpr CardDefId kWhirlingTwirligig = 977;
constexpr CardDefId kInvigoratingBloom = 990;
constexpr CardDefId kEphemeralWard = 994;
constexpr CardDefId kResplendentRostrum = 1001;
constexpr CardDefId kScrutinizingScope = 1019;
constexpr CardDefId kZeroPointInflection = 1024;
constexpr CardDefId kNazumanNtofo = 1026;
constexpr CardDefId kTitanicShrine = 1044;
constexpr CardDefId kMechanicalBandit = 1066;
constexpr CardDefId kProtectorsShield = 1078;
constexpr CardDefId kBladeOfTheExile = 1105;
constexpr CardDefId kVanilla = 1;       // Blazing Scorcher, 5 Might
constexpr CardDefId kLongSword = 345;

class RadianceC8Test : public CardTestFixture {
protected:
    GameObjectId addGearOnBoard(PlayerId owner, CardDefId def_id) {
        auto id = state.createObject();
        auto& g = state.getObject(id);
        g.owner = g.controller = owner;
        g.card_def_id = def_id;
        const auto& def = card_db.get(def_id);
        g.name = def.name;
        g.card_type = def.card_type;
        g.super_type = def.super_type;
        g.keywords = def.keywords;
        g.domains = def.domains;
        g.tags = def.tags;
        g.might_bonus = def.might_bonus;
        g.zone = ZoneType::Base;
        g.location = BaseLocation{owner};
        return id;
    }
};

TEST_F(RadianceC8Test, RunebladeAnvilBanishesTopAndAllowsPlay) {
    auto top = addToDeck(P1, kVanilla);
    auto anvil = addToHand(P1, kRunebladeAnvil);
    EnginePathAgent a1, a2;
    playThroughEngine(anvil, &a1, std::nullopt, &a2);
    EXPECT_EQ(deckSize(P1), 0);
    ASSERT_EQ(state.getObject(top).zone, ZoneType::Banishment);
    ASSERT_EQ(state.player(P1).banish_play_grants.size(), 1u);
    EXPECT_EQ(state.player(P1).banish_play_grants.front(), top);

    state.player(P1).rune_pool.energy += 10;
    state.player(P1).rune_pool.universal_power += 10;
    Intent play;
    play.type = IntentType::PlayCard;
    play.player = P1;
    play.card = top;
    play.play_source = Intent::PlaySource::Banishment;
    play.play_location = LocationId{BaseLocation{P1}};
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(play);
        settleLikeTheEngine(e);
    }, &a1, &a2);
    EXPECT_TRUE(state.getObject(top).location.has_value());
    EXPECT_TRUE(state.player(P1).banish_play_grants.empty());
}

TEST_F(RadianceC8Test, WhirlingTwirligigPlaysGoldExhausted) {
    auto gear = addGearOnBoard(P1, kWhirlingTwirligig);
    EnginePathAgent a1, a2;
    Intent act;
    act.type = IntentType::ActivateAbility;
    act.player = P1;
    act.ability_source = gear;
    act.ability_index = 0;
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(act);
        settleLikeTheEngine(e);
    }, &a1, &a2);
    EXPECT_TRUE(state.getObject(gear).is_exhausted);
    int gold = 0;
    for (auto& [id, obj] : state.objects.onBoard()) {
        if (obj.name == "Gold" && obj.controller == P1) {
            ++gold;
            EXPECT_TRUE(obj.is_exhausted);
        }
    }
    EXPECT_EQ(gold, 1);
}

TEST_F(RadianceC8Test, InvigoratingBloomBuffsAFriendlyUnit) {
    auto unit = addUnit(P1, kVanilla);
    auto bloom = addToHand(P1, kInvigoratingBloom);
    EnginePathAgent a1, a2;
    playThroughEngine(bloom, &a1, std::nullopt, &a2);
    EXPECT_EQ(state.getObject(unit).current_might, 8);
}

TEST_F(RadianceC8Test, EphemeralWardBuffsThenDiesWhenAUnitIsPlayed) {
    auto ward = addGearOnBoard(P1, kEphemeralWard);
    auto existing = addUnit(P1, kVanilla);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.getObject(existing).current_might, 7);

    auto played = addToHand(P1, kVanilla);
    EnginePathAgent a1, a2;
    playThroughEngine(played, &a1, std::nullopt, &a2);
    EXPECT_FALSE(state.getObject(ward).location.has_value());
}

TEST_F(RadianceC8Test, ResplendentRostrumExhaustDrawsAndBuffs) {
    auto unit = addUnit(P1, kVanilla);
    auto rostrum = addGearOnBoard(P1, kResplendentRostrum);
    addToDeck(P1, kVanilla);
    EnginePathAgent a1, a2;
    Intent act;
    act.type = IntentType::ActivateAbility;
    act.player = P1;
    act.ability_source = rostrum;
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(act);
        settleLikeTheEngine(e);
    }, &a1, &a2);
    EXPECT_EQ(handSize(P1), 1);
    EXPECT_EQ(state.getObject(unit).current_might, 8);
}

TEST_F(RadianceC8Test, ScrutinizingScopeDrawsWhenTheGuessMisses) {
    auto scope = addGearOnBoard(P1, kScrutinizingScope);
    auto top = addToDeck(P1, kLongSword);  // gear; first guess option is Unit
    state.player(P1).rune_pool.energy += 1;
    EnginePathAgent a1, a2;
    Intent act;
    act.type = IntentType::ActivateAbility;
    act.player = P1;
    act.ability_source = scope;
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(act);
        settleLikeTheEngine(e);
    }, &a1, &a2);
    EXPECT_EQ(state.getObject(top).zone, ZoneType::Hand);
    EXPECT_EQ(handSize(P1), 1);
}

TEST_F(RadianceC8Test, ZeroPointInflectionDrawsThenPunishesAFullHand) {
    auto zpi = addGearOnBoard(P1, kZeroPointInflection);
    for (int i = 0; i < 9; ++i) addToHand(P1, kVanilla);
    for (int i = 0; i < 4; ++i) addToDeck(P1, kVanilla);
    EnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        e.testHook_executor().drawCards(P1, 1);
        settleLikeTheEngine(e);
    }, &a1, &a2);
    EXPECT_EQ(handSize(P1), 0);
    EXPECT_FALSE(state.getObject(zpi).location.has_value());
    EXPECT_EQ(state.player(P2).score, 1);
}

TEST_F(RadianceC8Test, NazumanNtofoEquipsForOneEnergy) {
    auto unit = addUnit(P1, kVanilla);
    auto ntofo = addGearOnBoard(P1, kNazumanNtofo);
    state.player(P1).rune_pool.energy += 1;
    EnginePathAgent a1, a2;
    Intent equip;
    equip.type = IntentType::ActivateAbility;
    equip.player = P1;
    equip.ability_source = ntofo;
    equip.targets = {unit};
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(equip);
        settleLikeTheEngine(e);
    }, &a1, &a2);
    ASSERT_TRUE(state.getObject(ntofo).attached_to.has_value());
    EXPECT_EQ(*state.getObject(ntofo).attached_to, unit);
}

TEST_F(RadianceC8Test, TitanicShrineDrawsWhenThePlayedUnitIsMightiest) {
    auto shrine = addGearOnBoard(P1, kTitanicShrine);
    addUnit(P1, kVanilla, 2);
    addToDeck(P1, kVanilla);
    auto big = addToHand(P1, kVanilla);
    state.getObject(big).base_might = 6;
    state.getObject(big).current_might = 6;
    EnginePathAgent a1, a2;
    playThroughEngine(big, &a1, std::nullopt, &a2);
    EXPECT_TRUE(state.getObject(shrine).is_exhausted);
    EXPECT_EQ(handSize(P1), 1);
}

TEST_F(RadianceC8Test, MechanicalBanditDrawsTheLowestEnergyTop) {
    auto bandit = addGearOnBoard(P1, kMechanicalBandit);
    auto mine = addToDeck(P1, kVanilla);                 // 5 Energy
    auto theirs = addToDeck(P2, kZeroPointInflection);   // 9 Energy
    EnginePathAgent a1, a2;
    fireTriggerThroughEngine(bandit, TriggerType::AtStartOfBeginning, &a1, kInvalidId, &a2);
    EXPECT_EQ(state.getObject(mine).zone, ZoneType::Hand);
    EXPECT_EQ(state.getObject(theirs).zone, ZoneType::MainDeck);
    EXPECT_EQ(deckSize(P2), 1);
}

TEST_F(RadianceC8Test, ProtectorsShieldQuickDrawAttaches) {
    auto unit = addUnit(P1, kVanilla);
    auto shield = addToHand(P1, kProtectorsShield);
    EnginePathAgent a1, a2;
    playThroughEngine(shield, &a1, std::nullopt, &a2);
    ASSERT_TRUE(state.getObject(shield).attached_to.has_value());
    EXPECT_EQ(*state.getObject(shield).attached_to, unit);
    EXPECT_EQ(state.getObject(unit).current_might, 6);
}

TEST_F(RadianceC8Test, BladeOfTheExileEquipsByExhaustingAUnit) {
    auto unit = addUnit(P1, kVanilla);
    auto blade = addGearOnBoard(P1, kBladeOfTheExile);
    EnginePathAgent a1, a2;
    Intent equip;
    equip.type = IntentType::ActivateAbility;
    equip.player = P1;
    equip.ability_source = blade;
    equip.targets = {unit};
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(equip);
        settleLikeTheEngine(e);
    }, &a1, &a2);
    ASSERT_TRUE(state.getObject(blade).attached_to.has_value());
    EXPECT_EQ(*state.getObject(blade).attached_to, unit);
    EXPECT_TRUE(state.getObject(unit).is_exhausted);
    EXPECT_EQ(state.getObject(unit).current_might, 8);
}

}  // namespace riftbound::test::radiance_c8
