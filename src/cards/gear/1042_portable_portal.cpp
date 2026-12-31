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

class PortablePortal : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayThis; }
    void applyPassiveAura(GameState& state, PlayerId controller) const override {
        forEachSelfOnce(*this, state, controller, [&](GameObjectId sid, GameObject& self) {
            if (!self.location.has_value()) return;
            for (auto& [uid, u] : state.objects.onBoard()) {
                if (!u.isUnit() || u.controller != controller || !u.location.has_value())
                    continue;
                if (*u.location != *self.location) continue;
                auraKeyword(u, sid, Keyword::Ganking);
            }
        });
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto here = ctx.state.objectExists(ctx.source)
            ? ctx.state.getObject(ctx.source).location : std::nullopt;
        auto legal = chooseableUnits(ctx.state, ctx.controller, [&](const GameObject& o) {
            return here.has_value() && o.location.has_value() && *o.location == *here &&
                   o.is_exhausted;
        });
        const int conf = confirmOptional(ctx, "Portable Portal: pay [O] to ready a unit here?",
            [&]() {
                return !legal.empty() && payableOnePower(ctx.state, ctx.controller, Domain::Body);
            });
        if (conf < 1) return;
        const GameObjectId picked = pickTarget(ctx, "Portable Portal: ready a unit here", legal);
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;
        bool paid = picked != kInvalidId;
        if (costDueNow(ctx))
            paid = paid && payOnePower(ctx, ctx.controller, Domain::Body);
        if (finalizingChoices(ctx)) return;
        if (!paid) return;
        if (picked == kInvalidId || !ctx.state.objectExists(picked)) return;
        if (!ctx.state.getObject(picked).location.has_value()) return;
        ctx.executor.readyObject(picked);
        RIFT_TRACE(ctx.events, "PORTABLE PORTAL: paid [O], readied a unit here");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1042;
        d.def_id = R"RB(rad-087-167)RB";
        d.name = R"RB(Portable Portal)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-087/167)RB";
        d.collector_number = 87;
        d.card_type = CardType::Gear;
        d.domains = {Domain::Body};
        d.tags = {R"RB(Device)RB"};
        d.energy_cost = 2;
        d.rarity = Rarity::Rare;
        d.keywords.set(Keyword::Deploy);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
When you play this, you may pay [O] to ready a unit here.
Friendly units here have [Ganking]. (They can move from battlefield to battlefield.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/dba5c879aae5c614198eb8408e0104a1b0618102-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1042(CardRegistry& r) {
    r.registerCard(1042, std::make_unique<PortablePortal>());
}

}  // namespace riftbound
