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

class ZiggsShortFused : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayMe; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        // At resolution: where an effect plays a token (CR 420.3.b.2).
        if (!playBombTokens(ctx, 1, "Ziggs, Short-Fused: play a Bomb to a battlefield"))
            return;
        RIFT_TRACE(ctx.events, "ZIGGS, SHORT-FUSED: played a Bomb token");
    }
    // "Abilities of friendly gear deal 1 Bonus Damage." While Ziggs is on
    // the board, raise his controller's gear_ability_bonus_damage; dealDamage
    // adds it only when the damage source is gear. Copies stack.
    void applyPassiveAura(GameState& state, PlayerId controller) const override {
        forEachSelfOnce(*this, state, controller, [&](GameObjectId, GameObject& self) {
            if (self.location.has_value())
                state.player(controller).gear_ability_bonus_damage += 1;
        });
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 978;
        d.def_id = R"RB(rad-023-167)RB";
        d.name = R"RB(Ziggs, Short-Fused)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-023/167)RB";
        d.collector_number = 23;
        d.artist = R"RB(Pixelverse)RB";
        d.card_type = CardType::Unit;
        d.super_type = SuperType::Champion;
        d.domains = {Domain::Fury};
        d.tags = {R"RB(Ziggs)RB", R"RB(Zaun)RB", R"RB(Yordle)RB"};
        d.energy_cost = 5;
        d.power_cost = 1;
        d.might = 5;
        d.rarity = Rarity::Epic;
        d.ability_text = R"RB(When you play me, play a Bomb gear token to a battlefield. (It has [Deploy]. When it dies, deal 2 to an enemy there and kill your other Bombs there.)
Abilities of friendly gear deal 1 Bonus Damage.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/9df0d347bcfc0593cb724258ee07a1208c620848-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_978(CardRegistry& r) {
    r.registerCard(978, std::make_unique<ZiggsShortFused>());
}

}  // namespace riftbound
