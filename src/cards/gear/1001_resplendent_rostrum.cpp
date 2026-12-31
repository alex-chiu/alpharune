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

class ResplendentRostrum : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    TriggerType triggerType() const override { return TriggerType::WhenIBecomeExhausted; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        auto friendly = boardObjects(ctx.state, [&](const GameObject& o) {
            return o.isUnit() && o.controller == ctx.controller && o.location.has_value();
        });
        const GameObjectId tgt =
            pickTarget(ctx, "Resplendent Rostrum: give a friendly unit +3 [M]", friendly);
        if (finalizingChoices(ctx)) return;
        if (tgt == kInvalidId) return;
        ctx.executor.giveTemporaryMight(tgt, 3);
        RIFT_TRACE(ctx.events, "RESPLENDENT ROSTRUM: became exhausted -> +3 [M] this turn");
    }

    bool hasActivatedAbility() const override { return true; }
    ActivationCost getActivationCost() const override {
        return ActivationCost{.exhaust = true};
    }
    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        ctx.executor.drawCards(ctx.controller, 1);
        ctx.executor.channelRunes(ctx.controller, 1, /*enter_exhausted=*/true);
        RIFT_TRACE(ctx.events, "RESPLENDENT ROSTRUM: [E] -> draw 1 and channel 1 exhausted");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1001;
        d.def_id = R"RB(rad-046-167)RB";
        d.name = R"RB(Resplendent Rostrum)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-046/167)RB";
        d.collector_number = 46;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Calm};
        d.energy_cost = 8;
        d.power_cost = 1;
        d.rarity = Rarity::Epic;
        d.ability_text = R"RB([E]: Draw 1 and channel 1 rune exhausted.
When this become exhausted, give a friendly unit +3 [M] this turn.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/df1c12e65cc3c63c96fb6c96b2071795f37f30a6-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1001(CardRegistry& r) {
    r.registerCard(1001, std::make_unique<ResplendentRostrum>());
}

}  // namespace riftbound
