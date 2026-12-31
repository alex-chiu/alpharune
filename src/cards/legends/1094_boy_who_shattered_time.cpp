#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class BoyWhoShatteredTime : public LegendCard {
public:
    const CardDef& def() const override { return def_; }

    EmpowerSpec empowerSpec() const override {
        auto spec = empowerCost(1);
        spec.cost.exhaust = true;
        return spec;
    }

    std::vector<ActivatedAbility> activatedAbilities() const override {
        std::vector<ActivatedAbility> out = {{
            .cost = {.exhaust = true, .disempower_self = true},
            .targets = {},
        }};
        appendEmpowerAbilities(out);
        return out;
    }

    void onActivate(CardContext& ctx, int ability_index,
                    const std::vector<GameObjectId>&) override {
        if (ability_index != 0) return;
        PlayerState::CostModifier mod;
        mod.next_unit_only = true;
        mod.energy_reduction = 2;
        mod.power_reduction = 1;
        ctx.state.player(ctx.controller).cost_modifiers.push_back(mod);
        ctx.state.player(ctx.controller).next_units_killed_at_end_of_turn++;
        RIFT_TRACE(ctx.events, "BOY WHO SHATTERED TIME: next unit costs [2][A] less and is killed at end of turn");
    }

    TriggerType triggerType() const override { return TriggerType::WhenYouPlayAUnit; }

    bool triggerCondition(const GameState& state, GameObjectId, PlayerId controller,
                          TriggerType trigger, GameObjectId) const override {
        if (trigger != TriggerType::WhenYouPlayAUnit) return true;
        return state.player(controller).next_units_killed_at_end_of_turn > 0;
    }

    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (ctx.firing_trigger == TriggerType::AtEndOfTurn) {
            const auto& ri = ctx.state.chain.resuming;
            if (!ri.has_value()) return;
            const GameObjectId it = ri->triggering_subject;
            if (it == kInvalidId || !ctx.state.objectExists(it)) return;
            if (!ctx.state.getObject(it).location.has_value()) return;
            ctx.executor.killObject(it);
            RIFT_TRACE(ctx.events, "BOY WHO SHATTERED TIME: kill at end of turn");
            return;
        }
        if (ctx.firing_trigger != TriggerType::WhenYouPlayAUnit &&
            ctx.firing_trigger != TriggerType::None)
            return;
        auto& pending = ctx.state.player(ctx.controller).next_units_killed_at_end_of_turn;
        if (pending <= 0) return;
        const auto& ri = ctx.state.chain.resuming;
        const GameObjectId unit = ri.has_value() ? ri->triggering_subject : kInvalidId;
        if (unit == kInvalidId || !ctx.state.objectExists(unit)) return;
        --pending;
        atEndOfTurnAbout(ctx, cardDefId(), unit);
        RIFT_TRACE(ctx.events, "BOY WHO SHATTERED TIME: gave the unit \"Kill me at end of turn\"");
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1094;
        d.def_id = R"RB(rad-139-167)RB";
        d.name = R"RB(Boy Who Shattered Time)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-139/167)RB";
        d.collector_number = 139;
        d.artist = R"RB(Envar Studio)RB";
        d.card_type = CardType::Legend;
        d.domains = {Domain::Fury, Domain::Mind};
        d.tags = {R"RB(Ekko)RB"};
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB([Empower] — [1], [E] (Use only if not Empowered.)
Disempower me, [E]: Reduce the cost of the next unit you play this turn by [2][A] and give it "Kill me at end of turn.")RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/8ca3ef446631784ce1d261e30f6a163843ffcb2b-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1094(CardRegistry& r) {
    r.registerCard(1094, std::make_unique<BoyWhoShatteredTime>());
}

}  // namespace riftbound
