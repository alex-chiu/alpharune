/// Radiance C10: the ten Radiance battlefields (RAD-157 through RAD-166).
/// Official printed text, 2026-12-30. Radiance errata does not change these cards.

#include "tests/cards/card_test_fixture.h"

#include "cards/card_helpers.h"
#include "core/intent.h"
#include "engine/game_engine.h"

#include <gtest/gtest.h>

#include <algorithm>

namespace riftbound::test::radiance_c10 {
namespace {

constexpr CardDefId kBandle = 1112;
constexpr CardDefId kBlackMarket = 1113;
constexpr CardDefId kBlackRose = 1114;
constexpr CardDefId kCosmicVista = 1115;
constexpr CardDefId kDurand = 1116;
constexpr CardDefId kFirelights = 1117;
constexpr CardDefId kHunters = 1118;
constexpr CardDefId kAmphitheater = 1119;
constexpr CardDefId kRakelstake = 1120;
constexpr CardDefId kMonastery = 1121;
constexpr CardDefId kBlastcone = 97;
constexpr CardDefId kChemtech = 3;
constexpr CardDefId kLeona = 79;
constexpr CardDefId kVanilla = 1;
constexpr CardDefId kRecruit = 954;
constexpr CardDefId kGold = 326;

class RadianceC10 : public CardTestFixture {
protected:
    GameObjectId installBattlefield(int bf, CardDefId def, std::optional<PlayerId> controller) {
        auto id = state.createObject();
        auto& obj = state.getObject(id);
        obj.card_def_id = def;
        obj.card_type = CardType::Battlefield;
        obj.name = card_db.get(def).name;
        obj.zone = ZoneType::BattlefieldZone;
        if (controller.has_value()) obj.controller = *controller;
        state.battlefields[static_cast<size_t>(bf)].card_object_id = id;
        state.battlefields[static_cast<size_t>(bf)].controller = controller;
        return id;
    }

    GameObjectId addRuneToDeck(PlayerId owner, Domain domain) {
        auto id = addRune(owner, domain);
        auto& obj = state.getObject(id);
        obj.zone = ZoneType::RuneDeck;
        obj.location.reset();
        state.player(owner).rune_deck.push_back(id);
        return id;
    }

    int countNamed(PlayerId who, const std::string& name) {
        int n = 0;
        for (const auto& [id, obj] : state.objects.onBoard())
            if (obj.controller == who && obj.name.get() == name) ++n;
        return n;
    }
};

TEST_F(RadianceC10, RegistryMatchesPrintedBattlefields) {
    EXPECT_EQ(card_db.get(kBandle).name, "Bandle Scouts' Academy");
    EXPECT_EQ(card_db.get(kBlackMarket).ability_text.find("[A][A]"), 0u);
    EXPECT_EQ(card_db.get(kBlackRose).name, "Black Rose Sanctum");
    EXPECT_EQ(card_db.get(kCosmicVista).name, "Cosmic Vista");
    EXPECT_EQ(card_db.get(kDurand).name, "Durand Memorial");
    EXPECT_EQ(card_db.get(kFirelights).name, "Firelights' Hideout");
    EXPECT_EQ(card_db.get(kHunters).name, "Hunters' Circle");
    EXPECT_EQ(card_db.get(kAmphitheater).name, "Packed Amphitheater");
    EXPECT_EQ(card_db.get(kRakelstake).name, "Rakelstake");
    EXPECT_EQ(card_db.get(kMonastery).name, "Ruined Monastery");
    for (CardDefId id : {kBandle, kBlackMarket, kBlackRose, kCosmicVista, kDurand,
                         kFirelights, kHunters, kAmphitheater, kRakelstake, kMonastery}) {
        EXPECT_NE(card_registry.get(id), nullptr);
        EXPECT_EQ(card_db.get(id).card_type, CardType::Battlefield);
    }
}

TEST_F(RadianceC10, BandleScoutsAcademyHidePlaysGoldExhausted) {
    installBattlefield(0, kBandle, P1);
    addUnit(P1, kVanilla, 2, 0);
    auto hidden = addToHand(P1, kBlastcone);
    state.player(P1).rune_pool.universal_power += 1;
    Intent hide;
    hide.type = IntentType::HideCard;
    hide.player = P1;
    hide.card = hidden;
    hide.chosen_battlefield = BattlefieldId::fromRaw(0);
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(hide);
        settleLikeTheEngine(e);
    });
    EXPECT_TRUE(state.getObject(hidden).is_hidden);
    EXPECT_EQ(countNamed(P1, "Gold"), 1);
    for (const auto& [id, obj] : state.objects.onBoard()) {
        if (obj.name.get() != "Gold") continue;
        EXPECT_TRUE(obj.is_exhausted);
        EXPECT_EQ(obj.card_def_id, kGold);
    }
}

TEST_F(RadianceC10, BlackMarketDrawsOnceOnYourTurnWithoutControl) {
    installBattlefield(0, kBlackMarket, P2);
    addToDeck(P1, kVanilla);
    addToDeck(P1, kChemtech);
    state.player(P1).rune_pool.universal_power += 2;
    Intent act;
    act.type = IntentType::ActivateAbility;
    act.player = P1;
    act.ability_source = state.battlefields[0].card_object_id;
    withEngine([&](GameEngine& e) {
        const auto legal = e.testHook_mainPhaseActions(P1);
        const bool offered = std::any_of(legal.begin(), legal.end(), [&](const Intent& i) {
            return i.type == IntentType::ActivateAbility &&
                   i.ability_source == act.ability_source;
        });
        EXPECT_TRUE(offered);
        e.testHook_executeIntent(act);
        settleLikeTheEngine(e);
        const auto again = e.testHook_mainPhaseActions(P1);
        const bool offered_again = std::any_of(again.begin(), again.end(), [&](const Intent& i) {
            return i.type == IntentType::ActivateAbility &&
                   i.ability_source == act.ability_source;
        });
        EXPECT_FALSE(offered_again);
    });
    EXPECT_EQ(state.player(P1).hand.size(), 1u);
}

TEST_F(RadianceC10, BlackRoseSanctumFirstNontokenDeathPlaysRecruit) {
    installBattlefield(0, kBlackRose, P1);
    auto dying = addUnit(P1, kVanilla, 2, 0);
    resolveThroughEngine([&](EffectExecutor& exec, GameState&) { exec.killObject(dying); });
    EXPECT_EQ(countNamed(P1, "Recruit"), 1);
    for (const auto& [id, obj] : state.objects.onBoard()) {
        if (obj.name.get() != "Recruit") continue;
        EXPECT_EQ(obj.card_def_id, kRecruit);
        EXPECT_EQ(obj.controller, P1);
        ASSERT_TRUE(obj.location.has_value());
        EXPECT_TRUE(std::holds_alternative<BaseLocation>(*obj.location));
    }
    auto second = addUnit(P1, kChemtech, 2, 0);
    resolveThroughEngine([&](EffectExecutor& exec, GameState&) { exec.killObject(second); });
    EXPECT_EQ(countNamed(P1, "Recruit"), 1);
}

TEST_F(RadianceC10, CosmicVistaHoldScoresWhenRuneDeckEmpty) {
    installBattlefield(0, kCosmicVista, P1);
    addUnit(P1, kVanilla, 2, 0);
    state.player(P1).rune_deck.clear();
    const int before = state.player(P1).score;
    withEngine([&](GameEngine& e) {
        e.testHook_scoreHold(P1, BattlefieldId::fromRaw(0));
        settleLikeTheEngine(e);
    });
    EXPECT_EQ(state.player(P1).score, before + 2);
}

TEST_F(RadianceC10, DurandMemorialDefendGivesTankThisCombat) {
    installBattlefield(0, kDurand, P2);
    addUnit(P1, kVanilla, 2, 0);
    auto defender = addUnit(P2, kChemtech, 2, 0);
    combatInProgress(0, P1);
    EnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
        settleLikeTheEngine(e);
        e.testHook_cleanup();
    }, &a1, &a2);
    EXPECT_TRUE(state.getObject(defender).hasKeyword(Keyword::Tank));
}

TEST_F(RadianceC10, FirelightsHideoutNextUnitHasAccelerate) {
    installBattlefield(0, kFirelights, P1);
    addUnit(P1, kVanilla, 2, 0);
    withEngine([&](GameEngine& e) {
        e.testHook_scoreConquer(P1, BattlefieldId::fromRaw(0));
        settleLikeTheEngine(e);
    });
    EXPECT_TRUE(state.player(P1).next_unit_has_accelerate);
    auto unit = addToHand(P1, kChemtech);
    addToHand(P1, kVanilla);   // Chemtech's play trigger discards 1
    state.player(P1).rune_pool.energy += 1;
    state.player(P1).rune_pool.universal_power += 1;
    EnginePathAgent agent;
    agent.pick = [](const std::vector<Intent>& legal) {
        for (const auto& i : legal)
            if (i.chosen_value == std::optional<int>{1} && !i.declines) return i;
        return legal.front();
    };
    playThroughEngine(unit, &agent);
    EXPECT_FALSE(state.getObject(unit).is_exhausted);
    EXPECT_FALSE(state.player(P1).next_unit_has_accelerate);
}

TEST_F(RadianceC10, HuntersCircleFirstPlayHereCostsOneLess) {
    installBattlefield(0, kHunters, P1);
    addUnit(P1, kVanilla, 2, 0);
    auto unit = addToHand(P1, kChemtech);
    addToHand(P1, kVanilla);
    state.player(P1).rune_pool.energy = 1;
    withEngine([&](GameEngine& e) {
        e.testHook_cleanup();
        const auto legal = e.testHook_mainPhaseActions(P1);
        bool to_circle = false;
        bool to_base = false;
        for (const auto& i : legal) {
            if (i.type != IntentType::PlayCard || i.card != unit) continue;
            if (i.play_location.has_value() &&
                std::holds_alternative<BattlefieldLocation>(*i.play_location))
                to_circle = true;
            if (i.play_location.has_value() &&
                std::holds_alternative<BaseLocation>(*i.play_location))
                to_base = true;
        }
        EXPECT_TRUE(to_circle);
        EXPECT_FALSE(to_base);
        Intent play;
        play.type = IntentType::PlayCard;
        play.player = P1;
        play.card = unit;
        play.play_location = BattlefieldLocation{BattlefieldId::fromRaw(0)};
        e.testHook_executeIntent(play);
        settleLikeTheEngine(e);
    });
    EXPECT_TRUE(state.getObject(unit).location.has_value());
    EXPECT_EQ(state.player(P1).rune_pool.energy, 0);
}

TEST_F(RadianceC10, PackedAmphitheaterChampionHereGetsPlusOne) {
    installBattlefield(0, kAmphitheater, P1);
    auto champ = addUnit(P1, kLeona, 0, 0);
    auto other = addUnit(P1, kVanilla, 2, 0);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.getObject(champ).current_might, card_db.get(kLeona).might + 1);
    EXPECT_EQ(state.getObject(other).current_might, 2);
}

TEST_F(RadianceC10, RakelstakeFirstPlayHerePredicts) {
    installBattlefield(0, kRakelstake, P1);
    addUnit(P1, kVanilla, 2, 0);
    addToDeck(P1, kLeona);
    auto first = addToHand(P1, kChemtech);
    addToHand(P1, kVanilla);
    EnginePathAgent agent;
    playThroughEngine(first, &agent, BattlefieldLocation{BattlefieldId::fromRaw(0)});
    EXPECT_GE(agent.predict_kept_by_default, 1);
    auto second = addToHand(P1, kVanilla);
    playThroughEngine(second, &agent, BattlefieldLocation{BattlefieldId::fromRaw(0)});
    EXPECT_EQ(agent.predict_kept_by_default, 1);
}

TEST_F(RadianceC10, RuinedMonasteryConquerMayDiscardAndChannel) {
    installBattlefield(0, kMonastery, P1);
    addUnit(P1, kVanilla, 2, 0);
    addToHand(P1, kChemtech);
    addRuneToDeck(P1, Domain::Fury);
    AcceptingEnginePathAgent agent;
    withEngine([&](GameEngine& e) {
        e.testHook_scoreConquer(P1, BattlefieldId::fromRaw(0));
        settleLikeTheEngine(e);
    }, &agent, nullptr);
    EXPECT_TRUE(state.player(P1).hand.empty());
    EXPECT_TRUE(state.player(P1).rune_deck.empty());
    bool found = false;
    for (const auto& [id, obj] : state.objects.onBoard()) {
        if (!obj.isRune() || obj.controller != P1) continue;
        found = true;
        EXPECT_TRUE(obj.is_exhausted);
    }
    EXPECT_TRUE(found);
}

}  // namespace
}  // namespace riftbound::test::radiance_c10
