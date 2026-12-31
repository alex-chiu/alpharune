#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include "cards/gear/equip_base.h"
#include <memory>
#include <string>

namespace riftbound {
namespace {

class NazumanNtofo : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    bool hasEquipAbility() const override { return true; }
    EquipCost equipCost(const GameState&, PlayerId, GameObjectId, GameObjectId) const override {
        return {.valid = true, .energy = 1};
    }
    int equippedShield() const override { return 2; }
    KeywordSet equippedKeywords() const override {
        KeywordSet k; k.set(Keyword::Shield); return k;
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1026;
        d.def_id = R"RB(rad-071-167)RB";
        d.name = R"RB(Nazuman Ntofo)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-071/167)RB";
        d.collector_number = 71;
        d.artist = R"RB(Yeon Art Studio)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Order};
        d.tags = {R"RB(Equipment)RB"};
        d.energy_cost = 1;
        d.might_bonus = 0;
        d.rarity = Rarity::Common;
        d.keywords.set(Keyword::Equip);
        d.ability_text = R"RB([Equip] [1] ([1]: Attach this to a unit you control.))RB";
        d.effect_text = R"RB([Shield 2] (+2 [M] while I'm a defender.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/9d518a6db3ae174096b09cf80cece2997f685ede-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1026(CardRegistry& r) {
    r.registerCard(1026, std::make_unique<NazumanNtofo>());
}

}  // namespace riftbound
