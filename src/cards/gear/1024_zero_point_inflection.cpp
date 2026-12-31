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

class ZeroPointInflection : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    std::vector<TriggerType> triggerTypes() const override {
        return {TriggerType::WhenYouPlayThis, TriggerType::WhenYouPlayACard,
                TriggerType::WhenYouDrawACard};
    }
    bool triggerCondition(const GameState& state, GameObjectId source, PlayerId controller,
                          TriggerType trigger, GameObjectId) const override {
        if (trigger != TriggerType::WhenYouDrawACard) return true;
        if (!state.objectExists(source) || !state.getObject(source).location.has_value())
            return false;
        const auto& ps = state.player(controller);
        const int drawn = ps.draws_this_turn - ps.draws_before_last_draw;
        const int others = static_cast<int>(ps.hand.size()) - drawn;
        return drawn >= 1 && others >= 9;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (ctx.firing_trigger == TriggerType::WhenYouDrawACard) {
            auto hand = ctx.state.player(ctx.controller).hand;
            for (auto cid : hand) ctx.executor.applyDiscard(ctx.controller, cid);
            if (ctx.state.objectExists(ctx.source) &&
                ctx.state.getObject(ctx.source).location.has_value())
                ctx.executor.killObject(ctx.source);
            // At resolution: choose an opponent (CR 355.10.e).
            const PlayerId opp = opponent(ctx.controller);
            auto chosen = pickValueAs(ctx, ctx.controller,
                                      "Zero Point Inflection: choose an opponent",
                                      {std::string(toString(opp))});
            if (!chosen.has_value()) return;
            ctx.executor.scorePoints(opp, 1);
            RIFT_TRACE(ctx.events, "ZERO POINT INFLECTION: drew with 9+ others -> "
                                "discard hand, kill this, opponent scores 1");
            return;
        }
        ctx.executor.drawCards(ctx.controller, 2);
        RIFT_TRACE(ctx.events, "ZERO POINT INFLECTION: played a card -> draw 2");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1024;
        d.def_id = R"RB(rad-069-167)RB";
        d.name = R"RB(Zero Point Inflection)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-069/167)RB";
        d.collector_number = 69;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Mind};
        d.energy_cost = 9;
        d.power_cost = 2;
        d.rarity = Rarity::Epic;
        d.ability_text = R"RB(When you play a card, draw 2.
When you draw 1 or more cards with 9 or more other cards in your hand, discard your hand, kill this, and choose an opponent. They score 1 point.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/5e0646270d27f9fa78f4c3a637695e5cdeb8ee67-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1024(CardRegistry& r) {
    r.registerCard(1024, std::make_unique<ZeroPointInflection>());
}

}  // namespace riftbound
