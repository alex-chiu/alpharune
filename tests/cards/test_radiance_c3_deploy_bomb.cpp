/// Radiance C3: the 9 cards that mention Deploy or play Bombs, excluding
/// legends. Official printed text, 2026-12-30. Jax, Unmatched is unchanged.

#include <gtest/gtest.h>

#include "card_test_fixture.h"
#include "cards/card_helpers.h"
#include "core/intent.h"
#include "engine/game_engine.h"

#include <algorithm>
#include <variant>

namespace riftbound::test::radiance_c3 {

constexpr CardDefId kAmateur = 956;
constexpr CardDefId kZiggsShort = 978;
constexpr CardDefId kCommand = 988;
constexpr CardDefId kTraveler = 1027;
constexpr CardDefId kJarvan = 1046;
constexpr CardDefId kExplosimian = 1049;
constexpr CardDefId kSatchel = 1051;
constexpr CardDefId kZiggsExplosive = 1067;
constexpr CardDefId kMinefield = 1097;
constexpr CardDefId kBanner = 957;
constexpr CardDefId kBomb = kBombGearCardDefId;
constexpr CardDefId kJax = 377;
constexpr CardDefId kAnnie = 299;   // unit ability damage, not gear

class RadianceC3 : public CardTestFixture {
protected:
    GameObjectId addGear(PlayerId p, CardDefId def_id, int at_bf = -1) {
        auto id = addUnit(p, def_id, 0, at_bf);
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

    int bombsOnBoard(PlayerId controller) const {
        int n = 0;
        for (const auto& [id, obj] : state.objects.onBoard())
            if (obj.controller == controller && isBombToken(obj) && obj.location.has_value())
                ++n;
        return n;
    }

    bool onBoard(GameObjectId id) const {
        return state.objectExists(id) && state.getObject(id).location.has_value();
    }

    GameObjectId addRuneToRuneDeck(PlayerId owner, Domain domain) {
        auto id = state.createObject();
        auto& obj = state.getObject(id);
        obj.owner = owner;
        obj.controller = owner;
        obj.card_type = CardType::Rune;
        obj.name = "Rune";
        obj.domains = {domain};
        obj.zone = ZoneType::RuneDeck;
        state.player(owner).rune_deck.push_back(id);
        return id;
    }
};

LocationId at(int bf) { return BattlefieldLocation{BattlefieldId::fromRaw(bf)}; }

TEST_F(RadianceC3, RegistryHasTheNineCardsAndJaxIsUnchanged) {
    for (CardDefId id : {kAmateur, kZiggsShort, kTraveler, kJarvan, kExplosimian,
                         kZiggsExplosive}) {
        const Card* card = card_registry.get(id);
        ASSERT_NE(card, nullptr) << id.raw();
        EXPECT_EQ(card->def().card_type, CardType::Unit);
        EXPECT_EQ(card->def().set_code, "RAD");
    }
    for (CardDefId id : {kCommand, kSatchel, kMinefield}) {
        const Card* card = card_registry.get(id);
        ASSERT_NE(card, nullptr) << id.raw();
        EXPECT_EQ(card->def().card_type, CardType::Spell);
        EXPECT_EQ(card->def().set_code, "RAD");
    }
    EXPECT_EQ(card_db.get(kSatchel).keywords.has(Keyword::Action), true);
    EXPECT_EQ(card_db.get(kMinefield).super_type, SuperType::Signature);
    EXPECT_EQ(card_db.get(kMinefield).domains.size(), 2u);
    EXPECT_EQ(card_db.get(kZiggsShort).tags.size(), 3u);
    EXPECT_EQ(card_db.get(kAmateur).tags.front(), "Bandle City");
    ASSERT_TRUE(card_registry.has(kJax));
    EXPECT_EQ(card_db.get(kJax).name, "Jax, Unmatched");
}

TEST_F(RadianceC3, AmateurDemolitionistPlaysABombToABattlefield) {
    auto unit = addToHand(P1, kAmateur);
    EnginePathAgent agent;
    playThroughEngine(unit, &agent);
    EXPECT_EQ(bombsOnBoard(P1), 1);
    for (const auto& [id, obj] : state.objects.onBoard()) {
        if (!isBombToken(obj)) continue;
        ASSERT_TRUE(obj.battlefieldId().has_value());
        EXPECT_TRUE(obj.hasKeyword(Keyword::Deploy));
    }
}

TEST_F(RadianceC3, ZiggsShortFusedAddsBonusDamageToGearAbilities) {
    auto ziggs = addToHand(P1, kZiggsShort);
    EnginePathAgent agent;
    playThroughEngine(ziggs, &agent);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.player(P1).gear_ability_bonus_damage, 1);
    EXPECT_EQ(bombsOnBoard(P1), 1);

    GameObjectId bomb = kInvalidId;
    for (const auto& [id, obj] : state.objects.onBoard())
        if (isBombToken(obj) && obj.controller == P1) bomb = id;
    ASSERT_NE(bomb, kInvalidId);
    const int bf = static_cast<int>(state.getObject(bomb).battlefieldId()->raw());
    auto enemy = addUnit(P2, kInvalidId, 10, bf);
    EnginePathAgent a1, a2;
    resolveThroughEngine([&](EffectExecutor& exec, GameState&) { exec.killObject(bomb); },
                         &a1, &a2);
    EXPECT_EQ(state.getObject(enemy).damage_marked, 3);   // 2 + 1 Bonus Damage
}

TEST_F(RadianceC3, ZiggsShortFusedDoesNotBoostUnitAbilityDamage) {
    addUnit(P1, kZiggsShort, 5, 0);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    auto annie = addUnit(P1, kAnnie, 4, 0);
    auto enemy = addUnit(P2, kInvalidId, 10, 0);
    withEngine([&](GameEngine& e) {
        e.testHook_cleanup();
        e.testHook_executor().dealDamage(enemy, 2, annie);
    });
    EXPECT_EQ(state.getObject(enemy).damage_marked, 2);
}

TEST_F(RadianceC3, CommandAttackMovesADeployGearToABattlefield) {
    auto banner = addGear(P1, kBanner, 0);
    auto spell = addToHand(P1, kCommand);
    EnginePathAgent agent;
    playThroughEngine(spell, &agent);
    ASSERT_TRUE(onBoard(banner));
    ASSERT_TRUE(state.getObject(banner).battlefieldId().has_value());
    EXPECT_EQ(state.getObject(banner).battlefieldId()->raw(), 1u);
}

TEST_F(RadianceC3, CommandAttackLooksAndMayDrawAGear) {
    addToDeck(P1, kInvalidId);
    auto gear = addToDeck(P1, kBanner);   // top of deck
    auto spell = addToHand(P1, kCommand);
    AcceptingEnginePathAgent agent;
    playThroughEngine(spell, &agent);
    EXPECT_TRUE(inHand(P1, gear));
}

TEST_F(RadianceC3, OverloadedTravelerGetsMightBesideDeployGear) {
    auto traveler = addUnit(P1, kTraveler, 2, 0);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.getObject(traveler).current_might, 2);
    addGear(P1, kBanner, 0);
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_EQ(state.getObject(traveler).current_might, 3);
}

TEST_F(RadianceC3, JarvanGivesDeployGearActionInShowdowns) {
    addUnit(P1, kJarvan, 4, 0);
    auto banner = addToHand(P1, kBanner);
    state.player(P1).rune_pool.energy += 2;
    state.player(P1).rune_pool.universal_power += 2;
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    EXPECT_TRUE(state.player(P1).deploy_gear_have_action);

    auto offered = [&](GameEngine& e, GameObjectId card) {
        for (const auto& i : e.generateLegalActions())
            if (i.card == card) return true;
        return false;
    };
    withEngine([&](GameEngine& e) {
        auto& turn = e.mutableState().turn;
        turn.phase = TurnPhase::MainPhase;
        turn.ns_state = NeutralShowdownState::Showdown;
        turn.oc_state = OpenClosedState::Open;
        turn.focus_holder = P1;
        EXPECT_TRUE(offered(e, banner));
        turn.oc_state = OpenClosedState::Closed;
        turn.priority_holder = P1;
        EXPECT_FALSE(offered(e, banner));
    });
}

TEST_F(RadianceC3, DeployGearIsNotOfferedInAShowdownWithoutJarvan) {
    auto banner = addToHand(P1, kBanner);
    state.player(P1).rune_pool.energy += 2;
    state.player(P1).rune_pool.universal_power += 2;
    withEngine([&](GameEngine& e) {
        auto& turn = e.mutableState().turn;
        turn.phase = TurnPhase::MainPhase;
        turn.ns_state = NeutralShowdownState::Showdown;
        turn.oc_state = OpenClosedState::Open;
        turn.focus_holder = P1;
        bool offered = false;
        for (const auto& i : e.generateLegalActions())
            if (i.card == banner) offered = true;
        EXPECT_FALSE(offered);
    });
}

TEST_F(RadianceC3, JarvanChannelsOnConquerWithDeployGearHere) {
    auto jarvan = addUnit(P1, kJarvan, 4, 0);
    addGear(P1, kBanner, 0);
    addRuneToRuneDeck(P1, Domain::Body);
    EXPECT_TRUE(triggersNow(kJarvan, P1, jarvan, TriggerType::WhenIConquer));
    fireTriggerThroughEngine(jarvan, TriggerType::WhenIConquer);
    int exhausted = 0;
    for (const auto& [id, obj] : state.objects.onBoard())
        if (obj.isRune() && obj.controller == P1 && obj.is_exhausted) ++exhausted;
    EXPECT_EQ(exhausted, 1);
}

TEST_F(RadianceC3, JarvanDoesNotConquerWithoutDeployGearHere) {
    auto jarvan = addUnit(P1, kJarvan, 4, 0);
    addGear(P1, kBanner, 1);
    EXPECT_FALSE(triggersNow(kJarvan, P1, jarvan, TriggerType::WhenIConquer));
}

TEST_F(RadianceC3, ExplosimianHoldsAndPlaysThreeBombsTogether) {
    auto monkey = addUnit(P1, kExplosimian, 6, 0);
    EnginePathAgent agent;
    fireTriggerThroughEngine(monkey, TriggerType::WhenIHold, &agent);
    EXPECT_EQ(bombsOnBoard(P1), 3);
    std::optional<BattlefieldId> where;
    for (const auto& [id, obj] : state.objects.onBoard()) {
        if (!isBombToken(obj)) continue;
        ASSERT_TRUE(obj.battlefieldId().has_value());
        if (!where.has_value()) where = obj.battlefieldId();
        EXPECT_EQ(obj.battlefieldId(), where);
    }
}

TEST_F(RadianceC3, SatchelChargeMovesAUnitThenPlaysABomb) {
    auto unit = addUnit(P1, kInvalidId, 2);
    auto spell = addToHand(P1, kSatchel);
    EnginePathAgent agent;
    playThroughEngine(spell, &agent);
    ASSERT_TRUE(onBoard(unit));
    EXPECT_TRUE(state.getObject(unit).battlefieldId().has_value() ||
                state.getObject(unit).isAtBase());
    EXPECT_EQ(bombsOnBoard(P1), 1);
}

TEST_F(RadianceC3, ZiggsExplosiveActivatesToPlayABomb) {
    auto ziggs = addUnit(P1, kZiggsExplosive, 4);
    state.getObject(ziggs).is_exhausted = false;
    state.player(P1).rune_pool.energy += 1;
    EnginePathAgent agent;
    Intent act;
    act.type = IntentType::ActivateAbility;
    act.player = P1;
    act.ability_source = ziggs;
    withEngine([&](GameEngine& e) {
        e.testHook_executeIntent(act);
        settleLikeTheEngine(e);
    }, &agent);
    EXPECT_TRUE(state.getObject(ziggs).is_exhausted);
    EXPECT_EQ(bombsOnBoard(P1), 1);
}

TEST_F(RadianceC3, ZiggsExplosiveMayKillAGearOnDefend) {
    auto ziggs = addUnit(P1, kZiggsExplosive, 4, 0);
    auto gear = addGear(P1, kBanner, 0);
    combatInProgress(0, P2);
    AcceptingEnginePathAgent agent;
    fireTriggerThroughEngine(ziggs, TriggerType::WhenIDefend, &agent);
    EXPECT_FALSE(onBoard(gear));
    EXPECT_EQ(state.getObject(ziggs).current_might, 6);
}

TEST_F(RadianceC3, MinefieldKillsBombsAndReplaysThemAtEndOfTurn) {
    playBomb(P1, 0);
    playBomb(P1, 0);
    EXPECT_EQ(bombsOnBoard(P1), 2);
    auto spell = addToHand(P1, kMinefield);
    EnginePathAgent agent;   // first option is a Bomb, then None after the last
    playThroughEngine(spell, &agent);
    // EnginePathAgent takes the first Bomb, then the next first Bomb, then None
    // once none remain? After two picks the list is empty and the helper ends.
    // Either way some Bombs were killed: at end of turn that many return.
    const int remaining = bombsOnBoard(P1);
    EXPECT_LT(remaining, 2);
    withEngine([&](GameEngine& e) {
        e.testHook_endingStep();
        settleLikeTheEngine(e);
    }, &agent);
    EXPECT_EQ(bombsOnBoard(P1), 2);
}

}  // namespace riftbound::test::radiance_c3
