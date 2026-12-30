#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace riftbound {
namespace {

// Radiance Bomb gear token (RAD-T02, CR 187.12). Numbered Radiance cards
// take ids 956-1122 (RAD-001 = 956); this token is the next id.
// "[Deploy] [Deathknell][>] Deal 2 to an enemy unit here and kill all other
// Bombs you control here."
class Bomb_1123 : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    TriggerType triggerType() const override { return TriggerType::WhenIDie; }

    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto here = battlefieldWhenItDied(ctx);
        const PlayerId controller = controllerWhenItLeft(ctx, ctx.source);
        const auto enemies = enemyUnitsHere(ctx, here, controller);
        const GameObjectId picked =
            pickTarget(ctx, "Bomb: deal 2 to an enemy unit here", enemies);
        if (finalizingChoices(ctx)) return;   // choices end here (CR 383.3)
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;   // waiting for the agent

        // A chosen unit that is gone or no longer here is a mistarget: the
        // damage is skipped, and "kill all other Bombs" still happens
        // (CR 359.3.e).
        if (picked != kInvalidId && ctx.state.objectExists(picked)) {
            const auto& unit = ctx.state.getObject(picked);
            if (unit.isUnit() && unit.location.has_value() && here.has_value() &&
                unit.location.get() == *here)
                ctx.executor.dealDamage(picked, 2, ctx.source);
        }

        if (!here.has_value()) return;
        const auto others = boardObjects(ctx.state, [&](const GameObject& obj) {
            return obj.id != ctx.source && obj.controller == controller &&
                   obj.location.has_value() && obj.location.get() == *here &&
                   isBomb(obj);
        });
        for (auto id : others) ctx.executor.killObject(id);
        RIFT_TRACE(ctx.events, "BOMB: deathknell dealt 2 and killed " +
                             std::to_string(others.size()) + " other Bombs here");
    }

private:
    static bool isBomb(const GameObject& obj) {
        if (obj.name.get() == "Bomb") return true;
        for (const auto& tag : obj.tags)
            if (tag == "Bomb") return true;
        return false;
    }

    static std::optional<LocationId> battlefieldWhenItDied(const CardContext& ctx) {
        if (!ctx.state.objectExists(ctx.source)) return std::nullopt;
        const auto& self = ctx.state.getObject(ctx.source);
        const auto& lk = asItLeft(ctx, ctx.source);
        const std::optional<LocationId> where =
            lk.valid && lk.died ? lk.location
            : self.location.has_value() ? self.location.get()
                                        : self.last_location;
        if (!where.has_value() ||
            !std::holds_alternative<BattlefieldLocation>(*where))
            return std::nullopt;
        return where;
    }

    static std::vector<GameObjectId> enemyUnitsHere(
        const CardContext& ctx, const std::optional<LocationId>& here,
        PlayerId controller) {
        if (!here.has_value()) return {};
        return chooseableUnits(ctx.state, controller, [&](const GameObject& obj) {
            return obj.controller != controller && obj.location.has_value() &&
                   obj.location.get() == *here;
        });
    }

    const CardDef def_ = [] {
        CardDef d;
        d.id = 1123;
        d.def_id = R"RB(rad-t02)RB";
        d.name = R"RB(Bomb)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-T02)RB";
        d.collector_number = 2;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.super_type = SuperType::Token;
        d.tags = {R"RB(Bomb)RB"};
        d.rarity = Rarity::Common;
        d.keywords.set(Keyword::Deploy);
        d.keywords.set(Keyword::Deathknell);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
[Deathknell][>] Deal 2 to an enemy unit here and kill all other Bombs you control here.)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_1123(CardRegistry& r) {
    r.registerCard(1123, std::make_unique<Bomb_1123>());
}

}  // namespace riftbound
