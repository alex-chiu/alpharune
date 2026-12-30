/// @file test_unverified_card_rulings.cpp
/// Rulings for cards the audit left UNVERIFIED, each against the Core Rules
/// and the card's official text. Tests drive the engine path.

#include "card_test_fixture.h"
#include "engine/chain_manager.h"
#include "engine/effect_executor.h"
#include "engine/game_engine.h"
#include "engine/trigger_manager.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

namespace riftbound::test {
namespace test_unverified_card_rulings {
namespace {

constexpr CardDefId kMaskOfForesight = 60;
constexpr CardDefId kZhonya = 77;
constexpr CardDefId kMalzahar = 113;
constexpr CardDefId kHextechRay = 9;
constexpr CardDefId kIncinerate = 301;
constexpr CardDefId kPrimalStrength = 154;
constexpr CardDefId kJinxRebel = 202;
constexpr CardDefId kDreamingTree = 287;
constexpr CardDefId kVoidHatchling = 341;
constexpr CardDefId kDunebreaker = 350;
constexpr CardDefId kCalledShot = 443;
constexpr CardDefId kJayce = 406;
constexpr CardDefId kVex = 467;
constexpr CardDefId kSunDisc = 21;
constexpr CardDefId kDazzlingAurora = 160;
constexpr CardDefId kSerratedDirk = 332;
constexpr CardDefId kRavenbloomPrefect = 889;
constexpr CardDefId kShadowClone = 955;
constexpr CardDefId kSealOfStrength = 163;
constexpr CardDefId kShipyardSkulker = 175;

class UnverifiedRulingsTest : public CardTestFixture {
protected:
    GameObject& o(GameObjectId id) { return state.getObject(id); }

    GameObjectId gear(PlayerId p, CardDefId def_id) {
        auto id = addToHand(p, def_id);
        auto& g = o(id);
        auto& hand = state.player(p).hand;
        hand.erase(std::remove(hand.begin(), hand.end(), id), hand.end());
        g.zone = ZoneType::Base;
        g.location = BaseLocation{p};
        return id;
    }

    GameObjectId battlefield(int bf, CardDefId def_id, PlayerId controller = P1) {
        auto id = state.createObject();
        auto& b = o(id);
        const auto& def = card_db.get(def_id);
        b.card_def_id = def_id;
        b.card_type = CardType::Battlefield;
        b.name = def.name;
        b.owner = b.controller = controller;
        b.zone = ZoneType::BattlefieldZone;
        state.battlefields[bf].card_object_id = id;
        state.battlefields[bf].controller = controller;
        return id;
    }

    void activate(GameObjectId source, std::vector<GameObjectId> targets = {},
                  AgentInterface* agent = nullptr) {
        Intent act;
        act.type = IntentType::ActivateAbility;
        act.player = o(source).controller;
        act.ability_source = source;
        act.ability_index = 0;
        act.targets = std::move(targets);
        withEngine([&](GameEngine& e) {
            e.testHook_executeIntent(act);
            settleLikeTheEngine(e);
        }, agent, nullptr, act.player);
    }

    int treeTriggers() const {
        int n = 0;
        for (const auto& it : state.chain.items)
            if (it.card_def_id == kDreamingTree && it.is_ability) ++n;
        return n;
    }
};

// ── 60 Mask of Foresight ────────────────────────────────────────────────────
// CR 740.2.a: alone = no other friendly unit at the same location.
// CR 323.2: every unit at a combat battlefield has its controller's designation.

TEST_F(UnverifiedRulingsTest, MaskOfForesight_TwoFriendlyUnitsDoNotTrigger) {
    auto mask = gear(P1, kMaskOfForesight);
    (void)mask;
    auto a = addUnit(P1, kInvalidId, 2, 0);
    auto b = addUnit(P1, kInvalidId, 2, 0);
    o(a).combat_designation = CombatDesignation::Attacker;
    o(b).combat_designation = CombatDesignation::Attacker;
    ChainManager cm(state, events, card_db);
    TriggerManager tm(state, events, card_db, cm, card_registry);
    tm.subscribe();
    events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
    EXPECT_EQ(state.chain.items.size(), 0u)
        << "two friendly units at the battlefield: neither attacks alone";
}

TEST_F(UnverifiedRulingsTest, MaskOfForesight_LoneUnitTriggers) {
    auto mask = gear(P1, kMaskOfForesight);
    auto lone = addUnit(P1, kInvalidId, 2, 0);
    o(lone).combat_designation = CombatDesignation::Attacker;
    ChainManager cm(state, events, card_db);
    TriggerManager tm(state, events, card_db, cm, card_registry);
    tm.subscribe();
    events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
    ASSERT_EQ(state.chain.items.size(), 1u);
    EXPECT_EQ(state.chain.items.back().source, mask);
    EXPECT_EQ(state.chain.items.back().triggering_subject, lone);
}

TEST_F(UnverifiedRulingsTest, MaskOfForesight_LateLoneJoinerTriggers) {
    auto mask = gear(P1, kMaskOfForesight);
    addUnit(P2, kInvalidId, 2, 0);
    combatInProgress(0, P2);
    auto joiner = addUnit(P1, kInvalidId, 2, 0);
    o(joiner).combat_designation = CombatDesignation::Defender;
    ChainManager cm(state, events, card_db);
    TriggerManager tm(state, events, card_db, cm, card_registry);
    tm.subscribe();
    events.emit(ObjectStateChangedEvent{joiner, "joined_combat"});
    bool found = false;
    for (const auto& it : state.chain.items)
        if (it.source == mask) found = true;
    EXPECT_TRUE(found) << "a lone defender that joins an ongoing combat";
}

// ── 113 Malzahar, Fanatic ───────────────────────────────────────────────────
// Kill is the cost. A replaced kill is still paid (CR 357.2.a). [Add] resolves
// as it is activated (CR 430.2). A target that left the board is not added for.

TEST_F(UnverifiedRulingsTest, Malzahar_KillAddsTwoUniversalPower) {
    auto malz = addUnit(P1, kMalzahar, 3);
    auto fodder = addUnit(P1, kInvalidId, 2);
    activate(malz, {fodder});
    EXPECT_FALSE(o(fodder).location.has_value());
    EXPECT_EQ(state.player(P1).rune_pool.universal_power, 2);
}

TEST_F(UnverifiedRulingsTest, Malzahar_ReplacedKillStillAdds) {
    auto malz = addUnit(P1, kMalzahar, 3);
    auto fodder = addUnit(P1, kInvalidId, 2);
    gear(P1, kZhonya);
    activate(malz, {fodder});
    EXPECT_TRUE(o(fodder).location.has_value()) << "Zhonya replaced the death";
    EXPECT_EQ(state.player(P1).rune_pool.universal_power, 2)
        << "a replaced kill cost is still paid (CR 357.2.a)";
}

TEST_F(UnverifiedRulingsTest, Malzahar_MissingTargetDoesNotAdd) {
    auto malz = addUnit(P1, kMalzahar, 3);
    auto fodder = addUnit(P1, kInvalidId, 2);
    o(fodder).location = std::nullopt;
    o(fodder).zone = ZoneType::Hand;
    state.player(P1).hand.push_back(fodder);
    activate(malz, {fodder});
    EXPECT_EQ(state.player(P1).rune_pool.universal_power, 0);
}

// ── 202 Jinx, Rebel ─────────────────────────────────────────────────────────
// "One or more" is one trigger per discard event. A later discard after that
// ability has resolved triggers again.

TEST_F(UnverifiedRulingsTest, JinxRebel_ALaterDiscardTriggersAgain) {
    auto jinx = addUnit(P1, kJinxRebel, 5);
    auto first = addToHand(P1, kShipyardSkulker);
    auto second = addToHand(P1, kShipyardSkulker);
    withEngine([&](GameEngine& e) {
        e.testHook_executor().applyDiscard(P1, first);
        settleLikeTheEngine(e);
    });
    EXPECT_EQ(o(jinx).temp_might_bonus, 1);
    withEngine([&](GameEngine& e) {
        e.testHook_executor().applyDiscard(P1, second);
        settleLikeTheEngine(e);
    });
    EXPECT_EQ(o(jinx).temp_might_bonus, 2)
        << "a later discard after the first ability resolved triggers again";
}

// ── 287 The Dreaming Tree ───────────────────────────────────────────────────
// Official errata: first time each turn, counted when the choice happens
// (CR 383.1), not when the ability resolves.

TEST_F(UnverifiedRulingsTest, DreamingTree_SecondChoiceBeforeResolveDoesNotQueue) {
    auto tree = battlefield(0, kDreamingTree);
    auto unit = addUnit(P1, kInvalidId, 2, 0);
    addToDeck(P1, kShipyardSkulker);
    addToDeck(P1, kShipyardSkulker);
    ChainManager cm(state, events, card_db);
    TriggerManager tm(state, events, card_db, cm, card_registry);
    tm.subscribe();
    ChainItem spell;
    spell.id = ChainItemId::fromRaw(1);
    spell.source = unit;
    spell.controller = P1;
    spell.is_spell = true;
    spell.status = ChainItemStatus::Finalized;
    spell.targets = {unit};
    state.chain.items.push_back(spell);
    state.chain.next_id = ChainItemId::fromRaw(2);
    events.emit(ObjectStateChangedEvent{unit, "chosen_by_controller"});
    EXPECT_EQ(treeTriggers(), 1);
    events.emit(ObjectStateChangedEvent{unit, "chosen_by_controller"});
    EXPECT_EQ(treeTriggers(), 1)
        << "the first choice this turn already met the trigger";
    (void)tree;
}

// ── 341 Void Hatchling ──────────────────────────────────────────────────────
// Reveal from a deck (CR 425.1) is replaced. A private look is not a reveal.

TEST_F(UnverifiedRulingsTest, VoidHatchling_TwoCopiesLookTwice) {
    addUnit(P1, kVoidHatchling, 2);
    addUnit(P1, kVoidHatchling, 2);
    withEngine([](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.player(P1).reveal_peek_count, 2);
    auto bottom = addToDeck(P1, kShipyardSkulker);
    auto mid = addToDeck(P1, kShipyardSkulker);
    auto top = addToDeck(P1, kShipyardSkulker);
    int looks = 0;
    EnginePathAgent agent([&](const std::vector<Intent>& legal) {
        if (legal.size() == 2 && !legal[0].choice_label.empty() &&
            legal[0].choice_label.rfind("Void Hatchling: ", 0) == 0) {
            ++looks;
            for (const auto& i : legal)
                if (i.chosen_value == 1) return i;   // recycle
        }
        for (const auto& i : legal)
            if (i.type == IntentType::PassPriority) return i;
        return legal.front();
    });
    EffectExecutor exec(state, events, card_db);
    exec.setAgentQuery([&](PlayerId, const std::vector<Intent>& ch) {
        return agent.selectAction(state, ch);
    });
    exec.lookBeforeReveal(P1);
    EXPECT_EQ(looks, 2);
    EXPECT_TRUE(inDeck(P1, top));
    EXPECT_TRUE(inDeck(P1, mid));
    (void)bottom;
}

// ── 350 Dunebreaker ─────────────────────────────────────────────────────────
// Play takes the card out of the hand first (CR 354). Entering is judged then.

TEST_F(UnverifiedRulingsTest, Dunebreaker_EntersReadyWhenTwoCardsRemain) {
    auto dune = addToHand(P1, kDunebreaker);
    addToHand(P1, kShipyardSkulker);
    addToHand(P1, kShipyardSkulker);
    playThroughEngine(dune);
    ASSERT_TRUE(o(dune).location.has_value());
    EXPECT_FALSE(o(dune).is_exhausted)
        << "hand of 3 including Dunebreaker: 2 remain as it enters";
}

TEST_F(UnverifiedRulingsTest, Dunebreaker_EntersExhaustedWhenThreeCardsRemain) {
    auto dune = addToHand(P1, kDunebreaker);
    addToHand(P1, kShipyardSkulker);
    addToHand(P1, kShipyardSkulker);
    addToHand(P1, kShipyardSkulker);
    playThroughEngine(dune);
    ASSERT_TRUE(o(dune).location.has_value());
    EXPECT_TRUE(o(dune).is_exhausted);
}

// ── 401 Temporal Portal ─────────────────────────────────────────────────────
// "Give the next spell ... [Repeat]". A spell that already prints Repeat gets
// another instance (CR 820.1.c.2).

TEST_F(UnverifiedRulingsTest, TemporalPortal_GrantsRepeatEvenIfTheSpellPrintsIt) {
    auto shot = addToHand(P1, kCalledShot);
    addToDeck(P1, kShipyardSkulker);
    addToDeck(P1, kShipyardSkulker);
    addToDeck(P1, kShipyardSkulker);
    addToDeck(P1, kShipyardSkulker);
    state.player(P1).grant_repeat_base_to_next_spell = true;
    state.player(P1).rune_pool.universal_power = 3;   // cost [P] + printed [P] + granted [P]
    int repeats = 0;
    EnginePathAgent agent([&](const std::vector<Intent>& legal) {
        if (legal.size() == 2 && legal[0].chosen_value.has_value() &&
            legal[1].chosen_value.has_value())
            ++repeats;
        for (const auto& i : legal)
            if (i.type == IntentType::PassPriority || i.type == IntentType::PassFocus)
                return i;
        if (!legal.empty() && legal[0].chosen_objects.empty() &&
            legal.back().chosen_objects.empty())
            return legal.front();   // decline Repeat; keep a looked-at card if asked
        return legal.front();
    });
    playThroughEngine(shot, &agent, std::nullopt, nullptr, /*fund=*/false);
    EXPECT_EQ(repeats, 2) << "printed Repeat and the granted Repeat are separate costs";
}

// ── 406 Jayce, Man of Progress ──────────────────────────────────────────────
// Permission: a gear with Energy cost no more than [7] from hand. A dearer
// gear neither gets the discount nor uses the permission up.

TEST_F(UnverifiedRulingsTest, Jayce_ADearerGearDoesNotUseThePermission) {
    auto jayce = addToHand(P1, kJayce);
    auto kill = gear(P1, kSerratedDirk);
    auto aurora = addToHand(P1, kDazzlingAurora);   // Energy [9]
    auto disc = addToHand(P1, kSunDisc);
    EnginePathAgent agent(EnginePathAgent::choosing(kill, EnginePathAgent::May::Yes));
    playThroughEngine(jayce, &agent);
    ASSERT_EQ(state.player(P1).cost_modifiers.size(), 1u);
    playThroughEngine(aurora);
    EXPECT_EQ(state.player(P1).cost_modifiers.size(), 1u)
        << "Energy cost 9 does not match \"no more than [7]\"";
    state.player(P1).rune_pool.energy = 0;
    state.player(P1).rune_pool.universal_power = 0;
    playThroughEngine(disc, nullptr, std::nullopt, nullptr, /*fund=*/false);
    EXPECT_TRUE(o(disc).location.has_value());
    EXPECT_TRUE(state.player(P1).cost_modifiers.empty());
}

// ── 467 Vex, Cheerless ──────────────────────────────────────────────────────
// "[1][A] less to a minimum of [1]": [1] is Energy (CR 356.4.e). Power may
// fall to 0 (CR 356.6).

TEST_F(UnverifiedRulingsTest, Vex_FriendlyEnergyDiscountStopsAtOne) {
    auto vex = addUnit(P1, kVex, 5, 0);
    combatInProgress(0, P1);
    withEngine([](GameEngine& e) { e.testHook_cleanup(); });
    auto two = addToHand(P1, kIncinerate);   // [2]
    auto one = addToHand(P1, kHextechRay);   // [1][F]
    auto& pool = state.player(P1).rune_pool;
    pool.energy = 1;
    pool.power[static_cast<int>(Domain::Fury)] = 0;
    withEngine([&](GameEngine& e) {
        EXPECT_TRUE(e.testHook_canAfford(P1, two))
            << "[2] becomes [1] after the [1] discount";
        EXPECT_TRUE(e.testHook_canAfford(P1, one))
            << "[1] stays [1]; the [A] half may fall to 0";
    });
    pool.energy = 0;
    withEngine([&](GameEngine& e) {
        EXPECT_FALSE(e.testHook_canAfford(P1, one))
            << "the minimum of [1] is Energy, so a [1] spell still costs [1]";
        EXPECT_FALSE(e.testHook_canAfford(P1, two));
    });
    (void)vex;
}

// ── 889 Ravenbloom Prefect ──────────────────────────────────────────────────
// The played gear's chain item is removed through the chain, not by erasing
// the item list.

TEST_F(UnverifiedRulingsTest, RavenbloomPrefect_RemovesTheGearPlayFromTheChain) {
    auto prefect = addUnit(P2, kRavenbloomPrefect, 3);
    auto gear_card = addToHand(P1, kSealOfStrength);
    EnginePathAgent them(EnginePathAgent::script({1}));   // banish me
    playThroughEngine(gear_card, nullptr, std::nullopt, &them);
    EXPECT_EQ(o(gear_card).zone, ZoneType::Banishment);
    EXPECT_FALSE(o(prefect).location.has_value());
    for (const auto& it : state.chain.items)
        EXPECT_NE(it.source, gear_card);
}

// ── 955 Shadow Clone ────────────────────────────────────────────────────────
// Core Rules 187.11 is the token's official text.

TEST_F(UnverifiedRulingsTest, ShadowClone_MatchesCoreRules187_11) {
    const auto& def = card_db.get(kShadowClone);
    EXPECT_EQ(def.might, 0);
    EXPECT_TRUE(def.domains.empty());
    EXPECT_EQ(def.ability_text,
              "When I attack, you may banish a unit from your trash. If you do, "
              "give me [Assault 4] this turn.");
}

}  // namespace
}  // namespace test_unverified_card_rulings
}  // namespace riftbound::test
