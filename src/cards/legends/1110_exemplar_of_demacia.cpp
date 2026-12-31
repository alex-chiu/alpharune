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

std::optional<BattlefieldId> gearBattlefield(const GameState& state, GameObjectId gear) {
    if (!state.objectExists(gear)) return std::nullopt;
    return state.getObject(gear).battlefieldId();
}

std::vector<GameObjectId> friendlyUnitsNotThere(const GameState& state, PlayerId player,
                                                BattlefieldId bf) {
    return chooseableUnits(state, player, [&](const GameObject& o) {
        if (o.controller != player || !o.location.has_value()) return false;
        auto here = o.battlefieldId();
        return !here.has_value() || *here != bf;
    });
}

class ExemplarOfDemacia : public LegendCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayAGear; }

    bool triggerCondition(const GameState& state, GameObjectId, PlayerId,
                          TriggerType trigger, GameObjectId subject) const override {
        if (trigger != TriggerType::WhenYouPlayAGear) return true;
        if (!state.objectExists(subject)) return false;
        const auto& gear = state.getObject(subject);
        return gear.isGear() && gear.hasKeyword(Keyword::Deploy) && gear.battlefieldId().has_value();
    }

    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto& ri = ctx.state.chain.resuming;
        const GameObjectId gear = ri.has_value() ? ri->triggering_subject : kInvalidId;
        const auto bf = gearBattlefield(ctx.state, gear);
        const bool ready = ctx.state.objectExists(ctx.source) &&
                           !ctx.state.getObject(ctx.source).is_exhausted;
        const auto units = bf.has_value()
            ? friendlyUnitsNotThere(ctx.state, ctx.controller, *bf)
            : std::vector<GameObjectId>{};
        const int conf = confirmOptional(
            ctx, "Exemplar of Demacia: exhaust me and pay [A] to move a friendly unit to that battlefield?",
            [&]() {
                return costAlreadyPaid(ctx) ||
                       (ready && !units.empty() &&
                        ctx.executor.canPayAnyPower(ctx.controller, 1));
            });
        if (conf < 1) return;
        const GameObjectId unit = pickTarget(
            ctx, "Exemplar of Demacia: move a friendly unit to that battlefield", units);
        if (unit == kInvalidId && !costAlreadyPaid(ctx)) return;
        bool paid = costAlreadyPaid(ctx);
        if (costDueNow(ctx) && !costUnpaid(ctx)) {
            if (!ready || !ctx.executor.payAnyPower(ctx.controller, 1)) {
                markCostUnpaid(ctx);
                paid = false;
            } else {
                ctx.executor.exhaustObject(ctx.source);
                paid = true;
            }
        }
        if (finalizingChoices(ctx)) return;
        if (!paid || costUnpaid(ctx)) return;
        if (unit == kInvalidId || !bf.has_value()) return;
        if (!ctx.state.objectExists(unit) || !ctx.state.getObject(unit).location.has_value())
            return;
        ctx.executor.moveToBattlefield(unit, *bf, ctx.controller);
        RIFT_TRACE(ctx.events, "EXEMPLAR OF DEMACIA: moved a friendly unit to the gear's battlefield");
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1110;
        d.def_id = R"RB(rad-155-167)RB";
        d.name = R"RB(Exemplar of Demacia)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-155/167)RB";
        d.collector_number = 155;
        d.artist = R"RB(Grafit Studio)RB";
        d.card_type = CardType::Legend;
        d.domains = {Domain::Body, Domain::Order};
        d.tags = {R"RB(Jarvan IV)RB"};
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB(When you play a gear with [Deploy], you may exhaust me and pay [A] to move a friendly unit to that battlefield.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/e85c005f938e44655f926bb406a47359ae51ecc1-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1110(CardRegistry& r) {
    r.registerCard(1110, std::make_unique<ExemplarOfDemacia>());
}

}  // namespace riftbound
