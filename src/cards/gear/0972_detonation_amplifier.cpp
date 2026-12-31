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

class DetonationAmplifier : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayThis; }
    int extraDeathknellHere(const GameState& state, GameObjectId self) const override {
        if (!state.objectExists(self) || !state.getObject(self).location.has_value()) return 0;
        return 1;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        auto legal = boardObjects(ctx.state, [&](const GameObject& o) {
            return o.controller == ctx.controller && o.id != ctx.source &&
                   (o.isUnit() || o.isGear());
        });
        // No return ahead of the "may": with nothing else to kill,
        // confirmOptional stores the "no" (CR 383.3.a).
        const int conf = confirmOptional(ctx,
            "Detonation Amplifier: kill another friendly unit or gear to draw 1?",
            [&]() { return costAlreadyPaid(ctx) || !legal.empty(); });
        if (conf < 1) return;
        // The kill is the cost of the draw, not a target (CR 355.10.c): the
        // permanent is gone when the ability resolves, and the draw still happens.
        const GameObjectId picked = pickCostObject(ctx,
            "Detonation Amplifier: kill another friendly unit or gear", legal);
        if (picked == kInvalidId && !costAlreadyPaid(ctx)) return;
        bool paid = costAlreadyPaid(ctx) || picked != kInvalidId;
        if (costDueNow(ctx) && !costUnpaid(ctx))
            paid = paid && killAsCost(ctx, picked);
        if (finalizingChoices(ctx)) return;
        if (!paid || costUnpaid(ctx)) return;
        ctx.executor.drawCards(ctx.controller, 1);
        RIFT_TRACE(ctx.events, "DETONATION AMPLIFIER: killed a friendly permanent, drew 1");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 972;
        d.def_id = R"RB(rad-017-167)RB";
        d.name = R"RB(Detonation Amplifier)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-017/167)RB";
        d.collector_number = 17;
        d.artist = R"RB(Fish Art Studio)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Fury};
        d.tags = {R"RB(Device)RB"};
        d.energy_cost = 4;
        d.power_cost = 1;
        d.rarity = Rarity::Rare;
        d.keywords.set(Keyword::Deploy);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
When you play this, you may kill another friendly unit or gear to draw 1.
Friendly [Deathknell] effects here trigger an additional time.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/0cd07e77e69a53b78486b07dd7610183c953d581-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_972(CardRegistry& r) {
    r.registerCard(972, std::make_unique<DetonationAmplifier>());
}

}  // namespace riftbound
