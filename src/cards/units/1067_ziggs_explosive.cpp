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

class ZiggsExplosive : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override {
        return kFinalizeActivate | kFinalizeTrigger;
    }
    bool hasActivatedAbility() const override { return true; }
    ActivationCost getActivationCost() const override {
        return ActivationCost{.exhaust = true, .energy = 1};
    }
    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (finalizingChoices(ctx)) return;   // no choices before the marker
        // At resolution: where an effect plays a token (CR 420.3.b.2).
        if (!playBombTokens(ctx, 1, "Ziggs, Explosive: play a Bomb to a battlefield"))
            return;
        RIFT_TRACE(ctx.events, "ZIGGS, EXPLOSIVE: played a Bomb token");
    }

    TriggerType triggerType() const override { return TriggerType::WhenIDefend; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        auto gears = boardObjects(ctx.state, [&](const GameObject& o) {
            return o.isGear() && o.controller == ctx.controller;
        });
        // Leading "you may": decided as the ability is finalized (CR 383.3).
        const int conf = confirmOptional(ctx,
            "Ziggs, Explosive: kill a friendly gear to give me +2 [M] this turn?",
            [&]() { return costAlreadyPaid(ctx) || !gears.empty(); });
        if (conf < 1) return;
        const GameObjectId picked = pickCostObject(ctx,
            "Ziggs, Explosive: kill a friendly gear", gears);
        if (picked == kInvalidId && !costAlreadyPaid(ctx)) return;
        bool paid = costAlreadyPaid(ctx) || picked != kInvalidId;
        if (costDueNow(ctx) && !costUnpaid(ctx))
            paid = paid && killAsCost(ctx, picked);
        if (finalizingChoices(ctx)) return;
        if (!paid || costUnpaid(ctx)) return;
        ctx.executor.giveTemporaryMight(ctx.source, 2);
        RIFT_TRACE(ctx.events, "ZIGGS, EXPLOSIVE: killed a friendly gear, +2 [M] this turn");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1067;
        d.def_id = R"RB(rad-112-167)RB";
        d.name = R"RB(Ziggs, Explosive)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-112/167)RB";
        d.collector_number = 112;
        d.artist = R"RB(Yeon Art Studio)RB";
        d.card_type = CardType::Unit;
        d.super_type = SuperType::Champion;
        d.domains = {Domain::Chaos};
        d.tags = {R"RB(Ziggs)RB", R"RB(Zaun)RB", R"RB(Yordle)RB"};
        d.energy_cost = 4;
        d.might = 4;
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB([1], [E]: Play a Bomb gear token to a battlefield. (It has [Deploy]. When it dies, deal 2 to an enemy there and kill your other Bombs there.)
When I defend, you may kill a friendly gear to give me +2 [M] this turn.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/f0c1f1f3b69b31a69f9637ece841b5ee1029cdd3-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1067(CardRegistry& r) {
    r.registerCard(1067, std::make_unique<ZiggsExplosive>());
}

}  // namespace riftbound
