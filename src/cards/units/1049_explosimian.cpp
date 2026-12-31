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

class Explosimian : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
    TriggerType triggerType() const override { return TriggerType::WhenIHold; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        // At resolution: where an effect plays a token (CR 420.3.b.2).
        if (!playBombTokens(ctx, 3, "Explosimian: play three Bombs to a single battlefield"))
            return;
        RIFT_TRACE(ctx.events, "EXPLOSIMIAN: played three Bomb tokens");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1049;
        d.def_id = R"RB(rad-094-167)RB";
        d.name = R"RB(Explosimian)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-094/167)RB";
        d.collector_number = 94;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Unit;
        d.domains = {Domain::Chaos};
        d.tags = {R"RB(Zaun)RB"};
        d.energy_cost = 6;
        d.might = 6;
        d.rarity = Rarity::Common;
        d.ability_text = R"RB(When I hold, play three Bomb gear tokens to a single battlefield. (They have [Deploy]. When each dies, deal 2 to an enemy there and kill your other Bombs there.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/f2590617229f3efc078aa2429f65b85101303200-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1049(CardRegistry& r) {
    r.registerCard(1049, std::make_unique<Explosimian>());
}

}  // namespace riftbound
