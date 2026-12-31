#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include "cards/card_helpers.h"
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class PillagedArmory : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    std::vector<TriggerType> triggerTypes() const override {
        return {TriggerType::WhenYouPlayThis, TriggerType::WhenYouConquerHere};
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        auto legal = chooseableUnits(ctx.state, ctx.controller, [&](const GameObject& o) {
            return o.controller == ctx.controller;
        });
        const GameObjectId picked = pickTarget(ctx, "Pillaged Armory: buff a friendly unit", legal);
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;
        if (finalizingChoices(ctx)) return;
        if (picked == kInvalidId || !ctx.state.objectExists(picked)) return;
        if (!ctx.state.getObject(picked).location.has_value()) return;
        ctx.executor.buffUnit(picked);
        RIFT_TRACE(ctx.events, "PILLAGED ARMORY: buffed a friendly unit");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1028;
        d.def_id = R"RB(rad-073-167)RB";
        d.name = R"RB(Pillaged Armory)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-073/167)RB";
        d.collector_number = 73;
        d.card_type = CardType::Gear;
        d.domains = {Domain::Body};
        d.tags = {R"RB(Device)RB"};
        d.energy_cost = 1;
        d.rarity = Rarity::Common;
        d.keywords.set(Keyword::Deploy);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
When you play this or when you conquer here, [Buff] a friendly unit. (Give it a +1 [M] buff if it doesn't have one.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/374248eb65ca1e90a434652073dbbd3a12a11eda-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1028(CardRegistry& r) {
    r.registerCard(1028, std::make_unique<PillagedArmory>());
}

}  // namespace riftbound
