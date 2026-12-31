#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

std::vector<GameObjectId> readyFriendlyUnits(const GameState& state, PlayerId player) {
    return boardObjects(state, [&](const GameObject& o) {
        return o.isUnit() && o.controller == player && o.location.has_value() && !o.is_exhausted;
    });
}

class StarryEyedSongstress : public LegendCard {
public:
    const CardDef& def() const override { return def_; }

    AdditionalPlayCost additionalCostGrantedToSpell(const GameState& state,
                                                    PlayerId player) const override {
        AdditionalPlayCost out;
        const auto lid = state.player(player).legend_zone;
        if (lid == kInvalidId || !state.objectExists(lid)) return out;
        const auto& self = state.getObject(lid);
        if (self.card_def_id != cardDefId() || self.is_exhausted) return out;
        out.exists = true;
        out.payable = static_cast<int>(readyFriendlyUnits(state, player).size()) >= 3;
        out.best.energy_reduction = 2;
        return out;
    }

    PlayCostAdjust payAdditionalCostGrantedToSpell(
        CardContext& ctx, GameObjectId /*spell*/,
        const std::function<bool(const PlayCostAdjust&)>& affordable) override {
        const auto units = readyFriendlyUnits(ctx.state, ctx.controller);
        if (units.size() < 3) return {};
        if (!ctx.state.objectExists(ctx.source) || ctx.state.getObject(ctx.source).is_exhausted)
            return {};
        // Optional while the spell is affordable without it (CR 356).
        if (affordable(PlayCostAdjust{}) &&
            !ctx.executor.confirmNow(ctx.controller,
                "Starry-Eyed Songstress: exhaust me and three friendly units to reduce this spell's cost by [2]?"))
            return {};
        std::vector<GameObjectId> left = units;
        std::vector<GameObjectId> chosen;
        for (int i = 0; i < 3; ++i) {
            const GameObjectId pick = ctx.executor.chooseObjectNow(
                ctx.controller, left, "Starry-Eyed Songstress: exhaust a friendly unit");
            if (pick == kInvalidId) return {};
            chosen.push_back(pick);
            left.erase(std::remove(left.begin(), left.end(), pick), left.end());
        }
        ctx.executor.exhaustObject(ctx.source);
        for (auto id : chosen) ctx.executor.exhaustObject(id);
        PlayCostAdjust adj;
        adj.energy_reduction = 2;
        RIFT_TRACE(ctx.events, "STARRY-EYED SONGSTRESS: exhausted with three units, spell costs [2] less");
        return adj;
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1106;
        d.def_id = R"RB(rad-151-167)RB";
        d.name = R"RB(Starry-Eyed Songstress)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-151/167)RB";
        d.collector_number = 151;
        d.artist = R"RB(Naifan Zhang)RB";
        d.card_type = CardType::Legend;
        d.domains = {Domain::Mind, Domain::Order};
        d.tags = {R"RB(Seraphine)RB"};
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB(As an additional cost to play a spell, you may exhaust me and three friendly units to reduce the cost of that spell by [2].)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/399262205b15aa3b6306eb1d80a308791dcbe2ca-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1106(CardRegistry& r) {
    r.registerCard(1106, std::make_unique<StarryEyedSongstress>());
}

}  // namespace riftbound
