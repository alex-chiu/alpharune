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

class DurandMemorial : public BattlefieldCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    TriggerType triggerType() const override { return TriggerType::WhenYouDefendHere; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto here = battlefieldOfCard(ctx.state, ctx.source);
        auto legal = chooseableUnits(ctx.state, ctx.controller, [&](const GameObject& o) {
            if (o.controller != ctx.controller || !here) return false;
            auto at = o.battlefieldId();
            return at && *at == *here;
        });
        GameObjectId picked = pickTarget(ctx, "Durand Memorial: give a unit you control here [Tank]",
                                         legal);
        if (finalizingChoices(ctx)) return;
        if (picked == kInvalidId) return;
        if (!here.has_value()) return;
        if (!ctx.state.objectExists(picked) || !ctx.state.getObject(picked).location.has_value())
            return;
        ctx.executor.giveKeywordThisCombat(picked, Keyword::Tank, 1, *here);
        RIFT_TRACE(ctx.events, "DURAND MEMORIAL: defend -> " +
                            ctx.state.getObject(picked).name.get() + " gains [Tank] this combat");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1116;
        d.def_id = R"RB(rad-161-167)RB";
        d.name = R"RB(Durand Memorial)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-161/167)RB";
        d.collector_number = 161;
        d.artist = R"RB(Fish Art Studio)RB";
        d.card_type = CardType::Battlefield;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(When you defend here, choose a unit you control here. Give it [Tank] this combat. (It must be assigned combat damage first.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/b565fec4e11308f5f01416a1c914d50a1d17ca19-1039x744.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1116(CardRegistry& r) {
    r.registerCard(1116, std::make_unique<DurandMemorial>());
}

}  // namespace riftbound
