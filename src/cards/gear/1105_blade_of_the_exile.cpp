#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include "engine/resource_payment.h"
#include "cards/gear/equip_base.h"
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class BladeOfTheExile : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    bool hasEquipAbility() const override { return true; }
    EquipCost equipCost(const GameState&, PlayerId, GameObjectId, GameObjectId) const override {
        return {.valid = true, .power = 1, .power_any_domain = true};
    }
    bool equipExtraCostIsAlternative() const override { return true; }
    bool canPayEquipExtraCost(const GameState& state, PlayerId controller, GameObjectId,
                              GameObjectId) const override {
        return !readyFriendly(state, controller).empty();
    }
    bool payEquipExtraCost(CardContext& ctx, GameObjectId) override {
        auto ready = readyFriendly(ctx.state, ctx.controller);
        if (ready.empty()) return false;
        const GameObjectId picked =
            ctx.executor.chooseObjectNow(ctx.controller, ready, "exhaust a friendly unit");
        if (picked == kInvalidId) return false;
        ctx.executor.exhaustObject(picked);
        RIFT_TRACE(ctx.events, "  EQUIP_COST: exhausted a friendly unit");
        return true;
    }
    KeywordSet equippedKeywords() const override {
        KeywordSet k; k.set(Keyword::Ganking); return k;
    }
private:
    static std::vector<GameObjectId> readyFriendly(const GameState& state, PlayerId controller) {
        return boardObjects(state, [&](const GameObject& o) {
            return o.isUnit() && o.controller == controller && o.location.has_value() &&
                   !o.is_exhausted;
        });
    }
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1105;
        d.def_id = R"RB(rad-150-167)RB";
        d.name = R"RB(Blade of the Exile)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-150/167)RB";
        d.collector_number = 150;
        d.artist = R"RB(Polar Engine Studio)RB";
        d.card_type = CardType::Gear;
        d.super_type = SuperType::Signature;
        d.domains = {Domain::Calm, Domain::Chaos};
        d.tags = {R"RB(Equipment)RB", R"RB(Riven)RB"};
        d.energy_cost = 3;
        d.power_cost = 1;
        d.might_bonus = 3;
        d.rarity = Rarity::Epic;
        d.keywords.set(Keyword::Equip);
        d.ability_text = R"RB([Equip] — [A] or exhaust a friendly unit (Pay the cost: Attach this to a unit you control.))RB";
        d.effect_text = R"RB([Ganking] (I can move from battlefield to battlefield.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/04aaded01b23641e496e39f51882ccfe89715492-744x1040.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1105(CardRegistry& r) {
    r.registerCard(1105, std::make_unique<BladeOfTheExile>());
}

}  // namespace riftbound
