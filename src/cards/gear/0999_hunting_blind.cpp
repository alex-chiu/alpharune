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

class HuntingBlind : public GearCard {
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
                auraKeyword(u, sid, Keyword::Shield, 2);
            }
        });
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto here = ctx.state.objectExists(ctx.source)
            ? ctx.state.getObject(ctx.source).battlefieldId() : std::nullopt;
        auto legal = chooseableUnits(ctx.state, ctx.controller, [&](const GameObject& o) {
            if (o.controller == ctx.controller || !o.location.has_value()) return false;
            if (!here) return true;
            auto at = o.battlefieldId();
            return !at || *at != *here;
        });
        const int conf = confirmOptional(ctx, "Hunting Blind: move an enemy unit here?",
                                         [&]() { return here.has_value() && !legal.empty(); });
        if (conf < 1) return;
        const GameObjectId picked = pickTarget(ctx, "Hunting Blind: enemy unit to move here", legal);
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;
        if (finalizingChoices(ctx)) return;
        if (picked == kInvalidId || !here || !ctx.state.objectExists(picked)) return;
        if (!ctx.state.getObject(picked).location.has_value()) return;
        ctx.executor.moveToBattlefield(picked, *here);
        RIFT_TRACE(ctx.events, "HUNTING BLIND: moved an enemy unit here");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 999;
        d.def_id = R"RB(rad-044-167)RB";
        d.name = R"RB(Hunting Blind)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-044/167)RB";
        d.collector_number = 44;
        d.card_type = CardType::Gear;
        d.domains = {Domain::Calm};
        d.tags = {R"RB(Device)RB"};
        d.energy_cost = 4;
        d.power_cost = 2;
        d.rarity = Rarity::Epic;
        d.keywords.set(Keyword::Deploy);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
When you play this, you may move an enemy unit to this battlefield.
Friendly units here have [Shield 2]. (+2 [M] while they're defenders.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/0a625c22d828c83302132b0465dceb3ab11a08bc-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_999(CardRegistry& r) {
    r.registerCard(999, std::make_unique<HuntingBlind>());
}

}  // namespace riftbound
