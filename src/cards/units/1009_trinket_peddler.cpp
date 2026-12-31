#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include <memory>
#include <string>

namespace riftbound {
namespace {

class TrinketPeddler : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1009;
        d.def_id = R"RB(rad-054-167)RB";
        d.name = R"RB(Trinket Peddler)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-054/167)RB";
        d.collector_number = 54;
        d.artist = R"RB(Alessandro Poli)RB";
        d.card_type = CardType::Unit;
        d.domains = {Domain::Mind};
        d.tags = {R"RB(Bandle City)RB", R"RB(Yordle)RB"};
        d.energy_cost = 3;
        d.might = 3;
        d.rarity = Rarity::Common;
        d.keywords.set(Keyword::Disarm);
        d.disarm_value = 1;
        d.ability_text = R"RB([Disarm] (When I attack, give an enemy unit here -1 [M] this turn.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/78106b7cea441b13d108e532adc5ce063f448165-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_1009(CardRegistry& r) {
    r.registerCard(1009, std::make_unique<TrinketPeddler>());
}

}  // namespace riftbound
