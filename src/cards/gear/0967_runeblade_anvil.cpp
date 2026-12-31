#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <memory>
#include <string>

namespace riftbound {
namespace {

class RunebladeAnvil : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    std::vector<TriggerType> triggerTypes() const override {
        return {TriggerType::WhenYouPlayThis, TriggerType::WhenILeaveTheBoard};
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        auto& deck = ctx.state.player(ctx.controller).main_deck;
        if (deck.empty()) return;
        const GameObjectId top = deck.back();
        ctx.executor.banishObject(top, ctx.controller);
        if (!ctx.state.objectExists(top) ||
            ctx.state.getObject(top).zone != ZoneType::Banishment)
            return;
        // FAQ 2026-10-26: the permission lasts until this player's next Ending
        // Phase begins. Grants are cleared as that Ending Phase starts, so one
        // made during an Ending Phase lasts until the next one.
        ctx.state.player(ctx.controller).banish_play_grants.push_back(top);
        RIFT_TRACE(ctx.events, "RUNEBLADE ANVIL: banished the top card; may play it "
                            "until the next Ending Phase");
    }

    bool hasActivatedAbility() const override { return true; }
    ActivationCost getActivationCost() const override {
        return ActivationCost{.exhaust = true, .energy = 2, .power = 1,
                              .power_domain = Domain::Fury};
    }
    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (!ctx.state.objectExists(ctx.source) ||
            !ctx.state.getObject(ctx.source).location.has_value()) return;
        ctx.executor.killObject(ctx.source);
        RIFT_TRACE(ctx.events, "RUNEBLADE ANVIL: [2][R],[E] -> kill this");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 967;
        d.def_id = R"RB(rad-012-167)RB";
        d.name = R"RB(Runeblade Anvil)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-012/167)RB";
        d.collector_number = 12;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Fury};
        d.energy_cost = 1;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(When you play this or when this leaves the board, banish the top card of your Main Deck. Until your next Ending Phase, you may play that card. (You still pay its costs.)
[2][R], [E]: Kill this.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/11e2ddea70ec4dd8e562681a1ab1dfbc2b2dca0f-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_967(CardRegistry& r) {
    r.registerCard(967, std::make_unique<RunebladeAnvil>());
}

}  // namespace riftbound
