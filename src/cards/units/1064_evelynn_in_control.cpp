#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class EvelynnInControl : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
    TriggerType triggerType() const override { return TriggerType::WhenIHold; }
    // "When I hold, if you control a facedown card here, score 1 point."
    bool triggerCondition(const GameState& state, GameObjectId source,
                          PlayerId controller, TriggerType /*trigger*/,
                          GameObjectId /*subject*/) const override {
        if (!state.objectExists(source)) return false;
        const auto here = state.getObject(source).battlefieldId();
        if (!here) return false;
        for (const auto& bf : state.battlefields) {
            if (bf.id != *here) continue;
            for (auto id : bf.facedown) {
                if (!state.objectExists(id)) continue;
                if (state.getObject(id).controller == controller) return true;
            }
        }
        return false;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        ctx.executor.scorePoints(ctx.controller, 1);
        RIFT_TRACE(ctx.events, "EVELYNN, IN CONTROL: held with a facedown card here -> score 1");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1064;
        d.def_id = R"RB(rad-109-167)RB";
        d.name = R"RB(Evelynn, In Control)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-109/167)RB";
        d.collector_number = 109;
        d.artist = R"RB(Luscinia Studio)RB";
        d.card_type = CardType::Unit;
        d.super_type = SuperType::Champion;
        d.domains = {Domain::Chaos};
        d.tags = {R"RB(Evelynn)RB", R"RB(Demon)RB"};
        d.energy_cost = 4;
        d.power_cost = 1;
        d.might = 4;
        d.rarity = Rarity::Rare;
        d.keywords.set(Keyword::Disarm);
        d.disarm_value = 1;
        d.ability_text = R"RB([Disarm] (When I attack, give an enemy unit here -1 [M] this turn.)
When I hold, if you control a facedown card here, score 1 point.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/8c17158e6153eddb4b56abd8a09cbbd20600b049-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_1064(CardRegistry& r) {
    r.registerCard(1064, std::make_unique<EvelynnInControl>());
}

}  // namespace riftbound
