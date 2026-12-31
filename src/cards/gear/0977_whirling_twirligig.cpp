#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class WhirlingTwirligig : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    std::vector<ActivatedAbility> activatedAbilities() const override {
        return {
            {.cost = {.exhaust = true}},
            {.cost = {.exhaust = true, .kill_friendly_gear = true},
             .targets = {.count = 1}},
            {.cost = {.exhaust = true, .kill_friendly_unit = true},
             .targets = {.count = 1}},
        };
    }
    std::vector<GameObjectId> enumerateLegalTargets(
        const GameState& state, PlayerId controller, int ability_index) const override {
        std::vector<GameObjectId> out;
        for (const auto& [id, obj] : state.objects.onBoard()) {
            if (obj.controller != controller || !obj.location.has_value()) continue;
            if (ability_index == 1 && obj.isGear()) out.push_back(id);
            if (ability_index == 2 && obj.isUnit()) out.push_back(id);
        }
        std::sort(out.begin(), out.end());
        return out;
    }
    void onActivate(CardContext& ctx, int ability_index,
                    const std::vector<GameObjectId>&) override {
        if (ability_index == 0) {
            createGoldExhausted(ctx);
            RIFT_TRACE(ctx.events, "WHIRLING TWIRLIGIG: played a Gold gear token exhausted");
            return;
        }
        // At resolution: where an effect plays a token (CR 420.3.b.2).
        const int dest = pickTokenDest(*this, ctx,
            ability_index == 1 ? "Whirling Twirligig: where to play the Recruit"
                               : "Whirling Twirligig: where to play the Mech");
        if (dest < 0) return;
        if (ability_index == 1) {
            ctx.executor.createToken(ctx.controller, CardType::Unit, "Recruit",
                                     1, {"Recruit"}, KeywordSet{},
                                     destLocation(ctx.controller, dest),
                                     /*enter_ready=*/false, tokenPlayLocations(ctx));
            RIFT_TRACE(ctx.events, "WHIRLING TWIRLIGIG: played a 1 [M] Recruit");
        } else {
            ctx.executor.createToken(ctx.controller, CardType::Unit, "Mech",
                                     3, {"Mech"}, KeywordSet{},
                                     destLocation(ctx.controller, dest),
                                     /*enter_ready=*/false, tokenPlayLocations(ctx));
            RIFT_TRACE(ctx.events, "WHIRLING TWIRLIGIG: played a 3 [M] Mech");
        }
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 977;
        d.def_id = R"RB(rad-022-167)RB";
        d.name = R"RB(Whirling Twirligig)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-022/167)RB";
        d.collector_number = 22;
        d.artist = R"RB(Caravan Studio)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Fury};
        d.energy_cost = 4;
        d.power_cost = 1;
        d.rarity = Rarity::Epic;
        d.ability_text = R"RB([E]: Play a Gold gear token exhausted. (It has "[Reaction] Kill this, [E]: [Add] [A].")
Kill a friendly gear, [E]: Play a 1 [M] Recruit unit token.
Kill a friendly unit, [E]: Play a 3 [M] Mech unit token.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/a05ff95e5bb933664e09656973c72f4d39d8e701-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_977(CardRegistry& r) {
    r.registerCard(977, std::make_unique<WhirlingTwirligig>());
}

}  // namespace riftbound
