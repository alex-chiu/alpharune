#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include "cards/card_helpers.h"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class Disintegrate : public SpellCard {
public:
    const CardDef& def() const override { return def_; }
    // The death watch fires this onTrigger. The spell itself does not listen
    // for deaths: triggerType stays None.
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (ctx.firing_trigger != TriggerType::WhenIDie) return;
        // "If this kills it, do this: draw 1." — a reflexive trigger (CR 388).
        ctx.executor.queueReflexiveTrigger(ctx.source, ctx.controller, 0);
    }
    void onResolve(CardContext& ctx, const std::vector<GameObjectId>& targets) override {
        if (targets.empty()) return;
        ctx.executor.dealDamage(targets[0], 3, ctx.source);
        // Lethal damage kills in the following cleanup (CR 142.4.a, 323.4).
        // The draw waits for that death.
        watchIfThisDamageKills(ctx, targets[0]);
    }
    bool hasReflexiveTrigger() const override { return true; }
    void onReflexiveTrigger(CardContext& ctx, int /*index*/,
                            const std::vector<int32_t>& /*data*/) override {
        if (finalizingChoices(ctx)) return;   // nothing to choose
        ctx.executor.drawCards(ctx.controller, 1);
    }
    TargetRequirements getTargetRequirements() const override {
        return TargetRequirements{.count = 1, .must_be_unit = true, .must_be_at_battlefield = true};
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 5;
        d.def_id = R"RB(ogn-005-298)RB";
        d.name = R"RB(Disintegrate)RB";
        d.set_code = R"RB(OGN)RB";
        d.set_name = R"RB(Origins)RB";
        d.public_code = R"RB(OGN-005/298)RB";
        d.collector_number = 5;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Spell;
        d.domains = {Domain::Fury};
        d.energy_cost = 4;
        d.keywords.set(Keyword::Action);
        d.ability_text = R"RB([Action] (Play on your turn or in showdowns.)
Deal 3 to a unit at a battlefield. If this kills it, do this: draw 1.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/a27374ac3a81f3dfefb43c3c3237c23b4883cb5a-744x1039.png)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_5(CardRegistry& r) {
    r.registerCard(5, std::make_unique<Disintegrate>());
}

} // namespace riftbound
