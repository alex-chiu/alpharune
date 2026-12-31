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

class BlackRoseSanctum : public BattlefieldCard {
public:
    const CardDef& def() const override { return def_; }
    TriggerType triggerType() const override { return TriggerType::WhenAFriendlyUnitDies; }
    bool triggerCondition(const GameState& state, GameObjectId source, PlayerId controller,
                          TriggerType, GameObjectId subject) const override {
        if (subject == kInvalidId || !state.objectExists(subject)) return false;
        if (state.getObject(subject).isToken()) return false;
        const auto here = battlefieldOfCard(state, source);
        if (!here.has_value()) return false;
        const auto& bf = state.battlefields[*here];
        return bf.nontoken_unit_deaths_this_turn[playerIndex(controller)] == 1;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        LocationId loc{BaseLocation{ctx.controller}};
        ctx.executor.createToken(ctx.controller, CardType::Unit, "Recruit",
                                 1, {"Recruit"}, KeywordSet{}, loc, false, {},
                                 CardDefId{954});
        RIFT_TRACE(ctx.events, "BLACK ROSE SANCTUM: first non-token death here -> Recruit in base");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1114;
        d.def_id = R"RB(rad-159-167)RB";
        d.name = R"RB(Black Rose Sanctum)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-159/167)RB";
        d.collector_number = 159;
        d.artist = R"RB(Grafit Studio)RB";
        d.card_type = CardType::Battlefield;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(For each player, the first time each turn a non-token unit they control dies here, they play a 1 [M] Recruit unit token to their base.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/03ce18a231c7c919875b436b06bbe4e1a99c4831-1039x744.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1114(CardRegistry& r) {
    r.registerCard(1114, std::make_unique<BlackRoseSanctum>());
}

}  // namespace riftbound
