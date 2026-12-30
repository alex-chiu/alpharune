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

class PrimordialRoar : public SpellCard {
public:
    const CardDef& def() const override { return def_; }

    // "[Show Off] a unit." Friendly units on the board, including tokens,
    // and unit cards in hand.
    bool showOffMatches(const GameState& state, PlayerId, GameObjectId id, int,
                        bool) const override {
        return state.objectExists(id) && state.getObject(id).isUnit();
    }

    // "If you showed off a unit, deal damage equal to that unit's Might to a
    // unit." The Might is locked when the unit is shown off (CR 832.1.d.1).
    TargetRequirements getTargetRequirements() const override {
        return TargetRequirements{.count = 1, .must_be_unit = true};
    }
    bool needsPlayTimeTarget() const override { return true; }
    void onResolve(CardContext& ctx, const std::vector<GameObjectId>& /*targets*/) override {
        if (!showedOff(ctx.state, ctx.source)) return;
        auto legal = enumerateLegalTargets(ctx.state, ctx.controller);
        GameObjectId picked = pickTarget(ctx, "Primordial Roar", legal);
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;   // waiting for the target
        if (picked == kInvalidId || !ctx.state.objectExists(picked)) return;
        const int might = showedOffMight(ctx.state, ctx.source, 0);
        if (might >= 0) ctx.executor.dealDamage(picked, might, ctx.source);
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1037;
        d.def_id = R"RB(rad-082-167)RB";
        d.name = R"RB(Primordial Roar)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-082/167)RB";
        d.collector_number = 82;
        d.artist = R"RB(Polar Engine Studio)RB";
        d.card_type = CardType::Spell;
        d.domains = {Domain::Body};
        d.energy_cost = 4;
        d.power_cost = 2;
        d.rarity = Rarity::Uncommon;
        d.keywords.set(Keyword::ShowOff);
        d.ability_text = R"RB([Show Off] a unit. (As you play this, you may reveal a unit from hand or pick a friendly unit.)
If you showed off a unit, deal damage equal to that unit's Might to a unit.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/945633b0c2ed7f303245c917ffbcdb80dcfb524e-744x1039.png)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_1037(CardRegistry& r) {
    r.registerCard(1037, std::make_unique<PrimordialRoar>());
}

}  // namespace riftbound
