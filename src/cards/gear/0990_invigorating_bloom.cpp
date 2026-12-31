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

class InvigoratingBloom : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override {
        return kFinalizeTrigger | kFinalizeActivate;
    }
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayThis; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        auto friendly = boardObjects(ctx.state, [&](const GameObject& o) {
            return o.isUnit() && o.controller == ctx.controller && o.location.has_value();
        });
        const GameObjectId tgt =
            pickTarget(ctx, "Invigorating Bloom: give a friendly unit +3 [M]", friendly);
        if (finalizingChoices(ctx)) return;
        if (tgt == kInvalidId) return;
        ctx.executor.giveTemporaryMight(tgt, 3);
        RIFT_TRACE(ctx.events, "INVIGORATING BLOOM: play -> a friendly unit +3 [M] this turn");
    }

    std::vector<ActivatedAbility> activatedAbilities() const override {
        return {{.cost = {.exhaust = true}}};
    }
    bool canActivateAbilityAt(const GameState& state, PlayerId controller,
                              GameObjectId source, int ability_index) const override {
        if (!GearCard::canActivateAbilityAt(state, controller, source, ability_index))
            return false;
        return !mightyReady(state, controller).empty();
    }
    void onActivate(CardContext& ctx, int, const std::vector<GameObjectId>&) override {
        const bool paid = costAlreadyPaid(ctx);
        auto payers = mightyReady(ctx.state, ctx.controller, /*must_be_ready=*/!paid);
        const GameObjectId to_exhaust = pickCostObject(ctx,
            "Invigorating Bloom: exhaust a friendly Mighty unit", payers);
        if (to_exhaust == kInvalidId && !paid) return;
        if (costDueNow(ctx) && to_exhaust != kInvalidId) {
            if (ctx.state.getObject(to_exhaust).is_exhausted) return;
            ctx.executor.exhaustObject(to_exhaust);
        }
        if (finalizingChoices(ctx)) return;
        ctx.executor.drawCards(ctx.controller, 1);
        RIFT_TRACE(ctx.events, "INVIGORATING BLOOM: exhausted a Mighty unit -> draw 1");
    }
private:
    static std::vector<GameObjectId> mightyReady(const GameState& state, PlayerId controller,
                                                 bool must_be_ready = true) {
        return boardObjects(state, [&](const GameObject& o) {
            return o.isUnit() && o.controller == controller && o.location.has_value() &&
                   o.current_might >= 5 && (!must_be_ready || !o.is_exhausted);
        });
    }
    const CardDef def_ = [] {
        CardDef d;
        d.id = 990;
        d.def_id = R"RB(rad-035-167)RB";
        d.name = R"RB(Invigorating Bloom)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-035/167)RB";
        d.collector_number = 35;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Calm};
        d.energy_cost = 3;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(When you play this, give a friendly unit +3 [M] this turn.
Exhaust a friendly [Mighty] unit, [E]: Draw 1. (A unit is Mighty while it has 5+ [M].))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/66d4436ef5d7a7a81c60ee9b1b3ebae06162b7d2-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_990(CardRegistry& r) {
    r.registerCard(990, std::make_unique<InvigoratingBloom>());
}

}  // namespace riftbound
