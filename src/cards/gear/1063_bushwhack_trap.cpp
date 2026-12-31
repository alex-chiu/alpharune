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

class BushwhackTrap : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    // "While you or an ally control this battlefield, that player may hide an
    // additional card here." 1v1 has no allies: the extra slot is for this
    // gear's controller while they control the battlefield.
    void applyPassiveAura(GameState& state, PlayerId controller) const override {
        forEachSelfOnce(*this, state, controller, [&](GameObjectId, GameObject& self) {
            const auto bf = self.battlefieldId();
            if (!bf) return;
            for (auto& b : state.battlefields) {
                if (b.id != *bf) continue;
                if (!b.controller.has_value() || *b.controller != controller) continue;
                b.facedown_max_occupancy += 1;
            }
        });
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1063;
        d.def_id = R"RB(rad-108-167)RB";
        d.name = R"RB(Bushwhack Trap)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-108/167)RB";
        d.collector_number = 108;
        d.artist = R"RB(Fish Art Studio)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Chaos};
        d.tags = {R"RB(Device)RB"};
        d.energy_cost = 1;
        d.rarity = Rarity::Rare;
        d.keywords.set(Keyword::Deploy);
        d.ability_text = R"RB([Deploy] (Play this only to a battlefield. When an opponent holds here, kill this.)
While you or an ally control this battlefield, that player may hide an additional card here.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/120762e23a599ee14d3f88856fcf707154338fb0-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1063(CardRegistry& r) {
    r.registerCard(1063, std::make_unique<BushwhackTrap>());
}

}  // namespace riftbound
