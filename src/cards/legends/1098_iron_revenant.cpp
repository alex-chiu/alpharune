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

std::vector<GameObjectId> trashUnitsAndGear(const GameState& state, PlayerId player) {
    std::vector<GameObjectId> out;
    for (auto id : state.player(player).trash) {
        if (!state.objectExists(id)) continue;
        const auto& obj = state.getObject(id);
        if (obj.isUnit() || obj.isGear()) out.push_back(id);
    }
    std::sort(out.begin(), out.end());
    return out;
}

class IronRevenant : public LegendCard {
public:
    const CardDef& def() const override { return def_; }
    bool hasActivatedAbility() const override { return true; }
    bool abilityAddsResources() const override { return true; }
    bool isReactionAbility() const override { return true; }
    ActivationCost getActivationCost() const override { return {.exhaust = true}; }

    bool canActivateAbilityAt(const GameState& state, PlayerId controller, GameObjectId source,
                              int ability_index) const override {
        if (!Card::canActivateAbilityAt(state, controller, source, ability_index)) return false;
        return !trashUnitsAndGear(state, controller).empty();
    }

    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto options = trashUnitsAndGear(ctx.state, ctx.controller);
        if (options.empty()) return;
        const GameObjectId picked = ctx.executor.chooseObjectNow(
            ctx.controller, options, "Iron Revenant: banish a unit or gear from your trash");
        if (picked == kInvalidId) return;
        ctx.executor.banishObject(picked, ctx.controller);
        ctx.state.player(ctx.controller).rune_pool.unit_play_power += 1;
        RIFT_TRACE(ctx.events, "IRON REVENANT: banished a card from trash, added [A] to play a unit");
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1098;
        d.def_id = R"RB(rad-143-167)RB";
        d.name = R"RB(Iron Revenant)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-143/167)RB";
        d.collector_number = 143;
        d.artist = R"RB(TUTU)RB";
        d.card_type = CardType::Legend;
        d.domains = {Domain::Fury, Domain::Order};
        d.tags = {R"RB(Mordekaiser)RB"};
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB([Reaction][>] Banish a unit or gear from your trash, [E]: [Add] [A]. Spend this Power only to play units or gear. (Abilities that add resources can't be reacted to.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/90ec3319518771820909592eee963d34dab037bc-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1098(CardRegistry& r) {
    r.registerCard(1098, std::make_unique<IronRevenant>());
}

}  // namespace riftbound
