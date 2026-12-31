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

class DocksideLockUp : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    std::vector<TriggerType> triggerTypes() const override {
        return {TriggerType::WhenYouPlayThis, TriggerType::WhenYouHoldHere};
    }
    void onPlay(CardContext& ctx) override {
        if (ctx.state.objectExists(ctx.source))
            ctx.state.getObject(ctx.source).tracked_objects.clear();
    }
    bool triggerCondition(const GameState& state, GameObjectId source, PlayerId,
                          TriggerType trigger, GameObjectId) const override {
        if (trigger != TriggerType::WhenYouHoldHere) return true;
        if (!state.objectExists(source)) return false;
        for (auto bid : state.getObject(source).tracked_objects) {
            if (!state.objectExists(bid)) continue;
            const auto& card = state.getObject(bid);
            if (card.zone == ZoneType::Banishment && !card.isToken()) return true;
        }
        return false;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (ctx.firing_trigger == TriggerType::WhenYouHoldHere) {
            GameObjectId banished = kInvalidId;
            if (ctx.state.objectExists(ctx.source)) {
                for (auto bid : ctx.state.getObject(ctx.source).tracked_objects) {
                    if (!ctx.state.objectExists(bid)) continue;
                    const auto& card = ctx.state.getObject(bid);
                    if (card.zone == ZoneType::Banishment && !card.isToken()) {
                        banished = bid;
                        break;
                    }
                }
            }
            bool paid = banished != kInvalidId;
            if (costDueNow(ctx) && !costUnpaid(ctx))
                paid = paid && killAsCost(ctx, ctx.source);
            if (finalizingChoices(ctx)) return;
            // marker reached
            if (!paid || costUnpaid(ctx) || banished == kInvalidId) return;
            if (!ctx.state.objectExists(banished) ||
                ctx.state.getObject(banished).zone != ZoneType::Banishment)
                return;
            // At resolution: an effect play's location is chosen as it plays (CR 420.3.b.2).
            const int where = pickEffectPlayLocation(*this, ctx,
                "Dockside Lock-Up: play the banished card", banished);
            if (where == -1) return;
            ctx.executor.playIgnoringCost(ctx.controller, banished,
                                          effectPlayLocation(ctx.state, ctx.controller, where));
            RIFT_TRACE(ctx.events, "DOCKSIDE LOCK-UP: killed this, played the banished card");
            return;
        }

        const auto here = ctx.state.objectExists(ctx.source)
            ? ctx.state.getObject(ctx.source).location : std::nullopt;
        auto legal = chooseableUnits(ctx.state, ctx.controller, [&](const GameObject& o) {
            return here.has_value() && o.location.has_value() && *o.location == *here;
        });
        const GameObjectId picked = pickTarget(ctx, "Dockside Lock-Up: banish a unit here", legal);
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;
        if (finalizingChoices(ctx)) return;
        if (picked == kInvalidId || !ctx.state.objectExists(picked)) return;
        if (!ctx.state.getObject(picked).location.has_value()) return;
        ctx.executor.banishObject(picked);
        if (ctx.state.objectExists(ctx.source))
            ctx.state.getObject(ctx.source).tracked_objects.push_back(picked);
        RIFT_TRACE(ctx.events, "DOCKSIDE LOCK-UP: banished a unit here");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1091;
        d.def_id = R"RB(rad-136-167)RB";
        d.name = R"RB(Dockside Lock-Up)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-136/167)RB";
        d.collector_number = 136;
        d.card_type = CardType::Gear;
        d.domains = {Domain::Order};
        d.tags = {R"RB(Device)RB"};
        d.energy_cost = 6;
        d.power_cost = 2;
        d.rarity = Rarity::Epic;
        d.keywords.set(Keyword::Deploy);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
When you play this, banish a unit here.
When you hold here, kill this to play the banished card, ignoring its cost. (Tokens aren't cards.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/4f477ccc474cb16e4e9d681b388f0673f77fae5b-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1091(CardRegistry& r) {
    r.registerCard(1091, std::make_unique<DocksideLockUp>());
}

}  // namespace riftbound
