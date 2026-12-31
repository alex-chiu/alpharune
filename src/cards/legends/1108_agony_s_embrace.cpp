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

class AgonysEmbrace : public LegendCard {
public:
    const CardDef& def() const override { return def_; }
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayFromFacedown; }
    bool firstTimeEachTurn(TriggerType trigger) const override {
        return trigger == TriggerType::WhenYouPlayFromFacedown;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto& ri = ctx.state.chain.resuming;
        if (!ri.has_value() || ri->resume_point == 0)
            ctx.executor.drawCards(ctx.controller, 1);
        // At resolution: a discard from hand (CR 355.10.a).
        if (ctx.state.turn.turn_player != ctx.controller)
            discardOneThenAct(ctx, "Agony's Embrace: discard 1",
                              [](CardContext&, GameObjectId) {});
        RIFT_TRACE(ctx.events, "AGONY'S EMBRACE: drew 1" +
                   std::string(ctx.state.turn.turn_player != ctx.controller ? ", discarded 1" : ""));
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1108;
        d.def_id = R"RB(rad-153-167)RB";
        d.name = R"RB(Agony's Embrace)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-153/167)RB";
        d.collector_number = 153;
        d.artist = R"RB(Envar Studio)RB";
        d.card_type = CardType::Legend;
        d.domains = {Domain::Body, Domain::Chaos};
        d.tags = {R"RB(Evelynn)RB"};
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB(Once each turn, when you play a card from face down, draw 1. Then, if it's not your turn, discard 1.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/ca217b57d0e8d2e04e7a35105deaa6be17e854f0-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1108(CardRegistry& r) {
    r.registerCard(1108, std::make_unique<AgonysEmbrace>());
}

}  // namespace riftbound
