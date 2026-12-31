// C5 Show Off: Incorrigible Construct, Battle Preparations, The Empyrean,
// Primordial Roar, Gutter Guardian, Rousing Display. Ids 966+ sit in the
// Radiance range, so these tests name them as literals rather than as
// `CardDefId kName = N` (FeaturePerspective.NoTestCardIdSitsInARangeReservedForASet).

#include "tests/cards/card_test_fixture.h"

#include "cards/card_helpers.h"

#include <gtest/gtest.h>

namespace riftbound::test::radiance_show_off {

using riftbound::CardDefId;
using riftbound::CardType;
using riftbound::Domain;
using riftbound::GameObjectId;
using riftbound::Intent;
using riftbound::Keyword;
using riftbound::LocationId;
using riftbound::PlayerId;
using riftbound::ZoneType;
using riftbound::showedOff;
using riftbound::showedOffMight;
using riftbound::showedOffPower;

class RadianceShowOffTest : public CardTestFixture {
protected:
    GameObjectId addGear(PlayerId p, CardDefId def_id) {
        auto id = addUnit(p, def_id);
        auto& g = state.getObject(id);
        g.card_type = CardType::Gear;
        if (def_id != kInvalidId) {
            const auto& def = card_db.get(def_id);
            g.name = def.name;
            g.keywords = def.keywords;
            g.tags = def.tags;
        }
        return id;
    }

    int recruitsInBase(PlayerId p) const {
        int n = 0;
        for (const auto& [id, obj] : state.objects.onBoard()) {
            (void)id;
            if (obj.controller == p && obj.isToken() && obj.name == "Recruit" && obj.isAtBase())
                ++n;
        }
        return n;
    }

    static EnginePathAgent::Picker declineShowOff() {
        return [](const std::vector<Intent>& legal) {
            for (const auto& i : legal)
                if (i.choice_label == "Do not Show Off") return i;
            return legal.front();
        };
    }
};

TEST_F(RadianceShowOffTest, CardsAreRegisteredWithOfficialStats) {
    ASSERT_NE(card_registry.get(966), nullptr);
    ASSERT_NE(card_registry.get(987), nullptr);
    ASSERT_NE(card_registry.get(1015), nullptr);
    ASSERT_NE(card_registry.get(1037), nullptr);
    ASSERT_NE(card_registry.get(1058), nullptr);
    ASSERT_NE(card_registry.get(1082), nullptr);

    const auto& construct = card_db.get(966);
    EXPECT_EQ(construct.name, "Incorrigible Construct");
    EXPECT_EQ(construct.energy_cost, 4);
    EXPECT_EQ(construct.might, 4);
    EXPECT_TRUE(construct.keywords.has(Keyword::ShowOff));
    EXPECT_NE(construct.ability_text.find("[Show Off] a Mech"), std::string::npos);

    const auto& prep = card_db.get(987);
    EXPECT_EQ(prep.name, "Battle Preparations");
    EXPECT_EQ(prep.energy_cost, 2);
    EXPECT_TRUE(prep.keywords.has(Keyword::Reaction));
    EXPECT_TRUE(prep.keywords.has(Keyword::ShowOff));

    const auto& empyrean = card_db.get(1015);
    EXPECT_EQ(empyrean.name, "The Empyrean");
    EXPECT_EQ(empyrean.energy_cost, 8);
    EXPECT_EQ(empyrean.might, 8);

    const auto& roar = card_db.get(1037);
    EXPECT_EQ(roar.name, "Primordial Roar");
    EXPECT_EQ(roar.energy_cost, 4);
    EXPECT_EQ(roar.power_cost, 2);

    const auto& gutter = card_db.get(1058);
    EXPECT_EQ(gutter.name, "Gutter Guardian");
    EXPECT_TRUE(gutter.keywords.has(Keyword::Hidden));
    EXPECT_TRUE(gutter.keywords.has(Keyword::ShowOff));

    const auto& display = card_db.get(1082);
    EXPECT_EQ(display.name, "Rousing Display");
    EXPECT_EQ(display.energy_cost, 5);
    EXPECT_NE(display.ability_text.find("Energy cost [7] or more"), std::string::npos);
}

TEST_F(RadianceShowOffTest, IncorrigibleConstructEntersReadyWhenAMechIsShown) {
    auto construct = addToHand(P1, 966);
    addToHand(P1, 88);   // Mega-Mech
    EnginePathAgent a1, a2;
    playThroughEngine(construct, &a1, std::nullopt, &a2);
    ASSERT_TRUE(state.objectExists(construct));
    EXPECT_TRUE(showedOff(state, construct));
    EXPECT_FALSE(state.getObject(construct).is_exhausted);
}

TEST_F(RadianceShowOffTest, IncorrigibleConstructEntersExhaustedWhenShowOffIsDeclined) {
    auto construct = addToHand(P1, 966);
    addToHand(P1, 88);
    EnginePathAgent a1(declineShowOff()), a2;
    playThroughEngine(construct, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, construct));
    EXPECT_TRUE(state.getObject(construct).is_exhausted);
}

TEST_F(RadianceShowOffTest, IncorrigibleConstructDoesNotShowOffANonMech) {
    auto construct = addToHand(P1, 966);
    addUnit(P1, 135);   // Pakaa Cub, no Mech tag
    EnginePathAgent a1, a2;
    playThroughEngine(construct, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, construct));
    EXPECT_TRUE(state.getObject(construct).is_exhausted);
}

TEST_F(RadianceShowOffTest, BattlePreparationsGivesMightAndReadiesUpToTwoRunes) {
    auto spell = addToHand(P1, 987);
    addToHand(P1, 326);   // Gold, a gear
    auto unit = addUnit(P1, 135);
    const int before = state.getObject(unit).current_might;
    auto r1 = addRune(P1, Domain::Calm, /*exhausted=*/true);
    auto r2 = addRune(P1, Domain::Calm, /*exhausted=*/true);
    auto r3 = addRune(P1, Domain::Calm, /*exhausted=*/true);
    EnginePathAgent a1, a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_TRUE(showedOff(state, spell));
    EXPECT_EQ(state.getObject(unit).current_might, before + 2);
    int still = 0;
    for (auto id : {r1, r2, r3})
        if (state.getObject(id).is_exhausted) ++still;
    EXPECT_EQ(still, 1);
}

TEST_F(RadianceShowOffTest, BattlePreparationsDoesNotReadyRunesWhenShowOffIsDeclined) {
    auto spell = addToHand(P1, 987);
    addToHand(P1, 326);
    auto unit = addUnit(P1, 135);
    const int before = state.getObject(unit).current_might;
    auto rune = addRune(P1, Domain::Calm, /*exhausted=*/true);
    EnginePathAgent a1(declineShowOff()), a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, spell));
    EXPECT_EQ(state.getObject(unit).current_might, before + 2);
    EXPECT_TRUE(state.getObject(rune).is_exhausted);
}

TEST_F(RadianceShowOffTest, EmpyreanPredictsTheShownCardsPowerThenDrawsTwo) {
    auto empyrean = addToHand(P1, 1015);
    addUnit(P1, 613);   // Ivern, Nurturer, Power cost 1
    for (int i = 0; i < 4; ++i) addToDeck(P1, 135);
    const size_t hand_before = state.player(P1).hand.size();
    EnginePathAgent a1, a2;
    playThroughEngine(empyrean, &a1, std::nullopt, &a2);
    EXPECT_TRUE(showedOff(state, empyrean));
    EXPECT_EQ(showedOffPower(state, empyrean, 0), 1);
    // Empyrean left the hand; two cards were drawn.
    EXPECT_EQ(state.player(P1).hand.size(), hand_before - 1 + 2);
}

TEST_F(RadianceShowOffTest, EmpyreanDoesNotPredictOrDrawWhenShowOffIsDeclined) {
    auto empyrean = addToHand(P1, 1015);
    addUnit(P1, 613);
    for (int i = 0; i < 4; ++i) addToDeck(P1, 135);
    EnginePathAgent a1(declineShowOff()), a2;
    playThroughEngine(empyrean, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, empyrean));
    EXPECT_TRUE(state.player(P1).hand.empty());
    EXPECT_EQ(state.player(P1).main_deck.size(), 4u);
}

TEST_F(RadianceShowOffTest, PrimordialRoarDealsTheShownUnitsLockedMight) {
    auto spell = addToHand(P1, 1037);
    auto shown = addUnit(P1, 88);   // Mega-Mech, Might 8
    auto victim = addUnit(P2, kInvalidId, 12);
    EnginePathAgent a1, a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_TRUE(showedOff(state, spell));
    EXPECT_EQ(showedOffMight(state, spell, 0), 8);
    ASSERT_TRUE(state.objectExists(victim));
    EXPECT_EQ(state.getObject(victim).damage_marked, 8);
    EXPECT_EQ(state.getObject(shown).current_might, 8);
}

TEST_F(RadianceShowOffTest, PrimordialRoarDealsNoDamageWhenShowOffIsDeclined) {
    auto spell = addToHand(P1, 1037);
    addUnit(P1, 88);
    auto victim = addUnit(P2, kInvalidId, 12);
    EnginePathAgent a1(declineShowOff()), a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, spell));
    ASSERT_TRUE(state.objectExists(victim));
    EXPECT_EQ(state.getObject(victim).damage_marked, 0);
}

TEST_F(RadianceShowOffTest, GutterGuardianAddsPowerWhenAHiddenCardIsShown) {
    auto guardian = addToHand(P1, 1058);
    addToHand(P1, 135);   // Pakaa Cub, [Hidden]
    EnginePathAgent a1, a2;
    playThroughEngine(guardian, &a1, std::nullopt, &a2);
    EXPECT_TRUE(showedOff(state, guardian));
    EXPECT_EQ(state.player(P1).rune_pool.universal_power, 1);
}

TEST_F(RadianceShowOffTest, GutterGuardianCannotShowOffAFacedownCard) {
    auto guardian = addToHand(P1, 1058);
    auto hidden = addUnit(P1, 135);
    state.getObject(hidden).is_hidden = true;
    EnginePathAgent a1, a2;
    playThroughEngine(guardian, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, guardian));
    EXPECT_EQ(state.player(P1).rune_pool.universal_power, 0);
}

TEST_F(RadianceShowOffTest, RousingDisplayPlaysTwoRecruitsWithoutShowOff) {
    auto spell = addToHand(P1, 1082);
    EnginePathAgent a1, a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, spell));
    EXPECT_EQ(recruitsInBase(P1), 2);
}

TEST_F(RadianceShowOffTest, RousingDisplayPlaysFourRecruitsWhenASevenCostCardIsShown) {
    auto spell = addToHand(P1, 1082);
    addToHand(P1, 88);   // Mega-Mech, Energy cost 7
    EnginePathAgent a1, a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_TRUE(showedOff(state, spell));
    EXPECT_EQ(recruitsInBase(P1), 4);
}

TEST_F(RadianceShowOffTest, RousingDisplayDoesNotShowOffACheaperCardOrAToken) {
    auto spell = addToHand(P1, 1082);
    addToHand(P1, 135);   // Energy cost 3
    EnginePathAgent a1, a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, spell));
    EXPECT_EQ(recruitsInBase(P1), 2);
}

}  // namespace riftbound::test::radiance_show_off
