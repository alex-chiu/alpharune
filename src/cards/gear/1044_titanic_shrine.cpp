#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <memory>
#include <string>

namespace riftbound {
namespace {

class TitanicShrine : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayAUnit; }
    bool triggerCondition(const GameState& state, GameObjectId source, PlayerId,
                          TriggerType, GameObjectId subject) const override {
        if (!state.objectExists(source) || !state.getObject(source).location.has_value())
            return false;
        if (state.getObject(source).is_exhausted) return false;
        if (subject == kInvalidId || !state.objectExists(subject)) return false;
        const auto& played = state.getObject(subject);
        if (!played.isUnit() || !played.location.has_value()) return false;
        for (const auto& [id, obj] : state.objects.onBoard()) {
            if (id == subject || !obj.isUnit() || !obj.location.has_value()) continue;
            if (obj.current_might >= played.current_might) return false;
        }
        return true;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (!ctx.state.objectExists(ctx.source) ||
            !ctx.state.getObject(ctx.source).location.has_value()) return;
        if (ctx.state.getObject(ctx.source).is_exhausted) return;
        ctx.executor.exhaustObject(ctx.source);
        ctx.executor.drawCards(ctx.controller, 1);
        RIFT_TRACE(ctx.events, "TITANIC SHRINE: played the Mightiest unit -> exhaust, draw 1");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1044;
        d.def_id = R"RB(rad-089-167)RB";
        d.name = R"RB(Titanic Shrine)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-089/167)RB";
        d.collector_number = 89;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Body};
        d.energy_cost = 3;
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB(When you play a unit with Might greater than each other unit on the board, exhaust me to draw 1.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/7d027f4e30df4f7141799709f9fb785835adefed-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1044(CardRegistry& r) {
    r.registerCard(1044, std::make_unique<TitanicShrine>());
}

}  // namespace riftbound
