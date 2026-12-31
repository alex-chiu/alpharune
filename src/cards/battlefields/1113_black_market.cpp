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

class BlackMarket : public BattlefieldCard {
public:
    const CardDef& def() const override { return def_; }
    bool hasActivatedAbility() const override { return true; }
    bool activatedByAnyPlayer() const override { return true; }
    ActivationCost getActivationCost() const override {
        return ActivationCost{.power = 2, .power_any_domain = true};
    }
    static std::string usedKey(PlayerId p) {
        return std::string("__black_market_used_p") + std::to_string(playerIndex(p));
    }
    bool canActivateAbility(const GameState& state, PlayerId controller) const override {
        return state.turn.turn_player == controller;
    }
    bool canActivateAbilityAt(const GameState& state, PlayerId controller,
                              GameObjectId source, int ability_index) const override {
        if (!Card::canActivateAbilityAt(state, controller, source, ability_index)) return false;
        if (!state.objectExists(source)) return false;
        const auto it = state.getObject(source).card_counters.find(usedKey(controller));
        return it == state.getObject(source).card_counters.end() ||
               it->second != state.turn.turn_number + 1;
    }
    void noteActivated(GameState& state, GameObjectId self, PlayerId player) const override {
        if (!state.objectExists(self)) return;
        state.getObject(self).card_counters[usedKey(player)] = state.turn.turn_number + 1;
    }
    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        ctx.executor.drawCards(ctx.controller, 1);
        RIFT_TRACE(ctx.events, "BLACK MARKET: drew 1");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1113;
        d.def_id = R"RB(rad-158-167)RB";
        d.name = R"RB(Black Market)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-158/167)RB";
        d.collector_number = 158;
        d.artist = R"RB(Fish Art Studio)RB";
        d.card_type = CardType::Battlefield;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB([A][A]: Draw 1. Each player may use this ability once on their turn (even if they don't control this battlefield).)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/9a02ae108f32a8b88be47a94b5f0d39b5a06a6a1-1039x744.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1113(CardRegistry& r) {
    r.registerCard(1113, std::make_unique<BlackMarket>());
}

}  // namespace riftbound
