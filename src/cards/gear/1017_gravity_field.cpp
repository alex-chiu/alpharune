#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include "cards/card_helpers.h"
#include <memory>
#include <string>

namespace riftbound {
namespace {

class GravityField : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    std::vector<TriggerType> triggerTypes() const override {
        return {TriggerType::WhenIDie};
    }
    // "Opponents must pay [1][A] to move one or more units to this battlefield."
    // The tax is owed by the opponent of this gear's controller (Radiance FAQ:
    // the player who performs the move pays).
    void applyPassiveAura(GameState& state, PlayerId controller) const override {
        if (controller != PlayerId::Player1 && controller != PlayerId::Player2) return;
        const PlayerId opp = opponent(controller);
        forEachSelfOnce(*this, state, controller, [&](GameObjectId, GameObject& self) {
            const auto bf = self.battlefieldId();
            if (!bf) return;
            for (auto& b : state.battlefields) {
                if (b.id != *bf) continue;
                b.move_here_tax_energy[playerIndex(opp)] += 1;
                b.move_here_tax_power[playerIndex(opp)] += 1;
            }
        });
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        ctx.executor.drawCards(ctx.controller, 1);
        RIFT_TRACE(ctx.events, "GRAVITY FIELD: Deathknell, drew 1");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1017;
        d.def_id = R"RB(rad-062-167)RB";
        d.name = R"RB(Gravity Field)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-062/167)RB";
        d.collector_number = 62;
        d.artist = R"RB(Fish Art Studio)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Calm};
        d.tags = {R"RB(Device)RB"};
        d.energy_cost = 5;
        d.power_cost = 1;
        d.rarity = Rarity::Rare;
        d.keywords.set(Keyword::Deploy);
        d.keywords.set(Keyword::Deathknell);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
Opponents must pay [1][A] to move one or more units to this battlefield.
[Deathknell][>] Draw 1. (When I die, get the effect.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/51f589e5ed0f7316b6cb64ebc93c4ef3e75b7f46-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1017(CardRegistry& r) {
    r.registerCard(1017, std::make_unique<GravityField>());
}

}  // namespace riftbound
