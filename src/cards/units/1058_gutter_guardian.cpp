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

class GutterGuardian : public UnitCard {
public:
    const CardDef& def() const override { return def_; }

    // "[Show Off] a card with [Hidden]." Tokens are not cards. A facedown
    // card is never offered (Radiance patch notes; CR 832).
    bool showOffMatches(const GameState& state, PlayerId, GameObjectId id, int,
                        bool) const override {
        if (!state.objectExists(id)) return false;
        const auto& obj = state.getObject(id);
        return !obj.isToken() && obj.hasKeyword(Keyword::Hidden);
    }

    // "When you play me, if you showed off, [Add] [A]."
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayMe; }
    bool triggerCondition(const GameState& state, GameObjectId source, PlayerId,
                          TriggerType, GameObjectId) const override {
        return showedOff(state, source);
    }
    bool triggeredAbilityAdds(TriggerType) const override { return true; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        ctx.executor.addFloatingUniversalPower(ctx.controller, 1);
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1058;
        d.def_id = R"RB(rad-103-167)RB";
        d.name = R"RB(Gutter Guardian)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-103/167)RB";
        d.collector_number = 103;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Unit;
        d.domains = {Domain::Chaos};
        d.tags = {R"RB(Zaun)RB"};
        d.energy_cost = 3;
        d.might = 3;
        d.rarity = Rarity::Uncommon;
        d.keywords.set(Keyword::Hidden);
        d.keywords.set(Keyword::ShowOff);
        d.ability_text = R"RB([Hidden] (Hide now for [A] to react with later for [0].)
[Show Off] a card with [Hidden]. (As you play me, you may reveal such a card from hand or pick another friendly one on the board.)
When you play me, if you showed off, [Add] [A].)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/756827744317003e4992163ff9bf1dc991682de8-744x1039.png)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_1058(CardRegistry& r) {
    r.registerCard(1058, std::make_unique<GutterGuardian>());
}

}  // namespace riftbound
