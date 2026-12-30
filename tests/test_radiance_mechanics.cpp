// Radiance mechanics: Deploy, Disarm, and Show Off (CR 830-832).
// Test-only cards sit in the spare id range. No Radiance card class is
// registered here.

#include <gtest/gtest.h>

#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "engine/effect_executor.h"
#include "engine/game_engine.h"
#include "cards/card_test_fixture.h"
#include "core/events.h"

#include <algorithm>

namespace riftbound::test::radiance_mechanics {

constexpr CardDefId kDeployGear = 1940;
constexpr CardDefId kPlainGear = 1941;
constexpr CardDefId kDisarmUnit = 1942;
constexpr CardDefId kShowUnit = 1943;
constexpr CardDefId kShowSpell = 1944;
constexpr CardDefId kVanilla = 1945;

class DeployGearCard : public Card {
public:
    const CardDef& def() const override { return def_; }
private:
    CardDef def_ = [] {
        CardDef d;
        d.id = 1940;
        d.name = "Test Deploy Gear";
        d.card_type = CardType::Gear;
        d.energy_cost = 0;
        d.keywords.set(Keyword::Deploy);
        return d;
    }();
};

class PlainGearCard : public Card {
public:
    const CardDef& def() const override { return def_; }
private:
    CardDef def_ = [] {
        CardDef d;
        d.id = 1941;
        d.name = "Test Plain Gear";
        d.card_type = CardType::Gear;
        d.energy_cost = 0;
        return d;
    }();
};

class DisarmUnitCard : public Card {
public:
    const CardDef& def() const override { return def_; }
private:
    CardDef def_ = [] {
        CardDef d;
        d.id = 1942;
        d.name = "Test Disarm Unit";
        d.card_type = CardType::Unit;
        d.might = 3;
        d.keywords.set(Keyword::Disarm);
        d.disarm_value = 2;
        return d;
    }();
};

class ShowUnitCard : public Card {
public:
    const CardDef& def() const override { return def_; }
    bool showOffMatches(const GameState& state, PlayerId, GameObjectId id, int,
                        bool) const override {
        return state.objectExists(id) && state.getObject(id).isUnit();
    }
private:
    CardDef def_ = [] {
        CardDef d;
        d.id = 1943;
        d.name = "Test Show Off Unit";
        d.card_type = CardType::Unit;
        d.might = 2;
        d.keywords.set(Keyword::ShowOff);
        return d;
    }();
};

class ShowSpellCard : public Card {
public:
    const CardDef& def() const override { return def_; }
    bool showOffMatches(const GameState& state, PlayerId, GameObjectId id, int,
                        bool) const override {
        return state.objectExists(id) && state.getObject(id).isUnit();
    }
    void onResolve(CardContext&, const std::vector<GameObjectId>&) override {}
private:
    CardDef def_ = [] {
        CardDef d;
        d.id = 1944;
        d.name = "Test Show Off Spell";
        d.card_type = CardType::Spell;
        d.keywords.set(Keyword::ShowOff);
        return d;
    }();
};

class VanillaCard : public Card {
public:
    const CardDef& def() const override { return def_; }
private:
    CardDef def_ = [] {
        CardDef d;
        d.id = 1945;
        d.name = "Test Vanilla Unit";
        d.card_type = CardType::Unit;
        d.might = 4;
        return d;
    }();
};

class RadianceMechanicsTest : public CardTestFixture {
protected:
    void SetUp() override {
        CardTestFixture::SetUp();
        card_registry.registerCard(kDeployGear, std::make_unique<DeployGearCard>());
        card_registry.registerCard(kPlainGear, std::make_unique<PlainGearCard>());
        card_registry.registerCard(kDisarmUnit, std::make_unique<DisarmUnitCard>());
        card_registry.registerCard(kShowUnit, std::make_unique<ShowUnitCard>());
        card_registry.registerCard(kShowSpell, std::make_unique<ShowSpellCard>());
        card_registry.registerCard(kVanilla, std::make_unique<VanillaCard>());
        card_db.buildFromClasses(card_registry);
        state.turn.phase = TurnPhase::MainPhase;
        state.turn.turn_player = P1;
        state.turn.ns_state = NeutralShowdownState::Neutral;
        state.turn.oc_state = OpenClosedState::Open;
    }

    GameObjectId gearInHand(CardDefId id) { return addToHand(P1, id); }

    bool offersPlay(const std::vector<Intent>& actions, GameObjectId card, LocationId where) {
        for (const auto& a : actions) {
            if (a.card != card || a.type != IntentType::PlayCard) continue;
            if (a.play_location.has_value() && *a.play_location == where) return true;
        }
        return false;
    }
};

TEST_F(RadianceMechanicsTest, DeployGearIsOfferedOnlyAtBattlefields) {
    auto deploy = gearInHand(kDeployGear);
    auto plain = gearInHand(kPlainGear);
    withEngine([&](GameEngine& e) {
        const auto actions = e.testHook_mainPhaseActions(P1);
        EXPECT_FALSE(offersPlay(actions, deploy, BaseLocation{P1}));
        EXPECT_TRUE(offersPlay(actions, deploy, BattlefieldLocation{BattlefieldId::fromRaw(0)}));
        EXPECT_TRUE(offersPlay(actions, deploy, BattlefieldLocation{BattlefieldId::fromRaw(1)}));
        EXPECT_TRUE(offersPlay(actions, plain, BaseLocation{P1}));
        EXPECT_FALSE(offersPlay(actions, plain, BattlefieldLocation{BattlefieldId::fromRaw(0)}));
    });
}

TEST_F(RadianceMechanicsTest, DeployGearPlayedToABattlefieldStaysThere) {
    auto deploy = gearInHand(kDeployGear);
    playThroughEngine(deploy, nullptr, LocationId{BattlefieldLocation{BattlefieldId::fromRaw(0)}});
    ASSERT_TRUE(state.objectExists(deploy));
    ASSERT_TRUE(state.getObject(deploy).location.has_value());
    EXPECT_TRUE(state.getObject(deploy).isAtBattlefield());
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    ASSERT_TRUE(state.getObject(deploy).location.has_value());
    EXPECT_TRUE(state.getObject(deploy).isAtBattlefield());
}

TEST_F(RadianceMechanicsTest, PlainGearAtABattlefieldIsRecalled) {
    auto gear = state.createObject();
    auto& g = state.getObject(gear);
    g.owner = g.controller = P1;
    g.card_def_id = kPlainGear;
    g.card_type = CardType::Gear;
    g.name = "Test Plain Gear";
    g.zone = ZoneType::BattlefieldZone;
    g.location = BattlefieldLocation{BattlefieldId::fromRaw(0)};
    withEngine([&](GameEngine& e) { e.testHook_cleanup(); });
    ASSERT_TRUE(state.getObject(gear).location.has_value());
    EXPECT_TRUE(std::holds_alternative<BaseLocation>(*state.getObject(gear).location));
}

TEST_F(RadianceMechanicsTest, OpponentHoldKillsDeployGearHere) {
    auto gear = state.createObject();
    auto& g = state.getObject(gear);
    g.owner = g.controller = P1;
    g.card_def_id = kDeployGear;
    g.card_type = CardType::Gear;
    g.name = "Test Deploy Gear";
    g.keywords.set(Keyword::Deploy);
    g.zone = ZoneType::BattlefieldZone;
    g.location = BattlefieldLocation{BattlefieldId::fromRaw(0)};
    // The holder needs a unit there or the cleanup drops control.
    addUnit(P2, kVanilla, 0, 0);
    state.battlefields[0].controller = P2;
    withEngine([&](GameEngine& e) {
        e.testHook_scoreHold(P2, BattlefieldId::fromRaw(0));
        e.testHook_runChain();
        e.testHook_cleanup();
        e.testHook_runChain();
    });
    EXPECT_FALSE(state.getObject(gear).location.has_value());
}

TEST_F(RadianceMechanicsTest, DeployGearTokenIsCreatedAtABattlefield) {
    withEngine([&](GameEngine& e) {
        KeywordSet kws;
        kws.set(Keyword::Deploy);
        const auto at_bf = e.testHook_executor().createToken(
            P1, CardType::Gear, "Bomb", 0, {}, kws,
            BattlefieldLocation{BattlefieldId::fromRaw(0)});
        EXPECT_NE(at_bf, kInvalidId);
        const auto at_base = e.testHook_executor().createToken(
            P1, CardType::Gear, "Bomb", 0, {}, kws, BaseLocation{P1});
        EXPECT_EQ(at_base, kInvalidId);
    });
}

TEST_F(RadianceMechanicsTest, DisarmGivesAnEnemyHereMinusMight) {
    auto attacker = addUnit(P1, kDisarmUnit, 0, 0);
    auto enemy = addUnit(P2, kVanilla, 0, 0);
    EXPECT_EQ(state.getObject(attacker).disarm_value, 2);
    // combatInProgress stamps Attack / Defend as already checked, so the
    // start event itself has to be what queues Disarm.
    state.battlefields[0].combat_in_progress = true;
    state.battlefields[0].attacker = P1;
    state.battlefields[0].defender = P2;
    EnginePathAgent a1, a2;
    withEngine([&](GameEngine& e) {
        events.emit(CombatStartedEvent{BattlefieldId::fromRaw(0), P1, P2});
        e.testHook_runChain();
        e.testHook_cleanup();
    }, &a1, &a2);
    EXPECT_EQ(state.getObject(enemy).current_might, 2);  // 4 - 2
}

TEST_F(RadianceMechanicsTest, ShowOffLocksMightWhenTheUnitIsShown) {
    auto spell = addToHand(P1, kShowSpell);
    auto shown = addUnit(P1, kVanilla, 0, 0);
    EnginePathAgent a1, a2;   // accepts Show Off and picks the first object
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_TRUE(showedOff(state, spell));
    EXPECT_EQ(showedOffMight(state, spell, 0), 4);
    state.getObject(shown).temp_might_bonus = -2;
    state.getObject(shown).recomputeMight();
    EXPECT_EQ(state.getObject(shown).current_might, 2);
    EXPECT_EQ(showedOffMight(state, spell, 0), 4);
}

TEST_F(RadianceMechanicsTest, FacedownCardCannotBeShownOff) {
    auto spell = addToHand(P1, kShowSpell);
    auto hidden = addUnit(P1, kVanilla, 0, 0);
    state.getObject(hidden).is_hidden = true;
    EnginePathAgent a1, a2;
    playThroughEngine(spell, &a1, std::nullopt, &a2);
    EXPECT_FALSE(showedOff(state, spell));
}

TEST_F(RadianceMechanicsTest, AUnitCannotBeAttached) {
    auto unit = addUnit(P1, kVanilla, 0, -1);
    auto other = addUnit(P1, kShowUnit, 0, -1);
    withEngine([&](GameEngine& e) {
        EXPECT_FALSE(e.testHook_executor().attachGear(unit, other));
    });
    EXPECT_FALSE(state.getObject(unit).attached_to.has_value());
}

}  // namespace riftbound::test::radiance_mechanics
