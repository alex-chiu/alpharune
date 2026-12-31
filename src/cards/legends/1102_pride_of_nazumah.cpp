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

class PrideOfNazumah : public LegendCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeActivate; }
    bool hasActivatedAbility() const override { return true; }
    ActivationCost getActivationCost() const override {
        return ActivationCost{.exhaust = true, .energy = 1};
    }

    std::vector<GameObjectId> enumerateLegalTargets(
        const GameState& state, PlayerId controller, int) const override {
        return chooseableUnits(state, controller, [&](const GameObject& o) {
            return o.controller == controller;
        });
    }

    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const GameObjectId picked = pickTarget(
            ctx, "Pride of Nazumah: give a friendly unit \"I have [Assault] equal to my [Shield]\"",
            enumerateLegalTargets(ctx.state, ctx.controller, 0));
        if (finalizingChoices(ctx)) return;
        if (picked == kInvalidId || !ctx.state.objectExists(picked)) return;
        auto& unit = ctx.state.getObject(picked);
        if (!unit.location.has_value()) return;
        unit.card_counters["__assault_eq_shield"] = 1;
        RIFT_TRACE(ctx.events, "PRIDE OF NAZUMAH: " + unit.name +
                               " has [Assault] equal to its [Shield] this turn");
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1102;
        d.def_id = R"RB(rad-147-167)RB";
        d.name = R"RB(Pride of Nazumah)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-147/167)RB";
        d.collector_number = 147;
        d.artist = R"RB(Envar Studio)RB";
        d.card_type = CardType::Legend;
        d.domains = {Domain::Calm, Domain::Body};
        d.tags = {R"RB(K'Sante)RB"};
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB([1], [E]: Give a friendly unit "I have [Assault] equal to my [Shield]" this turn. (+1 [M] for each instance of Assault while it's an attacker.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/190a27bf844fa21105824efc19de4e71c3137df6-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1102(CardRegistry& r) {
    r.registerCard(1102, std::make_unique<PrideOfNazumah>());
}

}  // namespace riftbound
