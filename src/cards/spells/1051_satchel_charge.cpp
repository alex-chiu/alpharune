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

class SatchelCharge : public SpellCard {
public:
    const CardDef& def() const override { return def_; }

    static std::vector<GameObjectId> movableFriendly(const GameState& state, PlayerId controller) {
        return boardObjects(state, [&](const GameObject& o) {
            return o.isUnit() && o.controller == controller &&
                   !moveDests(state, o).empty();
        });
    }

    bool hasLegalTargets(const GameState& state, PlayerId controller) const override {
        return !movableFriendly(state, controller).empty();
    }

    // The unit and where it moves are chosen as the spell is played (CR 355).
    unsigned choicesAtFinalization() const override { return kFinalizeResolve; }
    FinalizeChoice mayChooseAtFinalization(const GameState& state, PlayerId controller,
                                           GameObjectId object) const override {
        return friendlyUnitChoice(state, controller, object, [&](const GameObject& u) {
            return !moveDests(state, u).empty();
        });
    }
    void onResolve(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto units = movableFriendly(ctx.state, ctx.controller);
        const GameObjectId picked = pickTarget(ctx, "Satchel Charge: move a friendly unit", units);
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;
        int dest = -2;
        if (picked != kInvalidId && ctx.state.objectExists(picked) &&
            ctx.state.getObject(picked).location.has_value()) {
            dest = pickMoveDest(*this, ctx, "Satchel Charge: move it to",
                                ctx.state.getObject(picked));
            if (dest == -1) return;
        }
        if (finalizingChoices(ctx)) return;   // choices end here (CR 355)

        if (picked != kInvalidId && dest >= 0 && ctx.state.objectExists(picked) &&
            ctx.state.getObject(picked).isUnit() &&
            ctx.state.getObject(picked).location.has_value()) {
            moveTo(ctx, picked, dest);
            RIFT_TRACE(ctx.events, "SATCHEL CHARGE: moved " + ctx.state.getObject(picked).name);
        }
        // "then play a Bomb" — the token is played even if the move mistargeted.
        // At resolution: where an effect plays a token (CR 420.3.b.2).
        if (!playBombTokens(ctx, 1, "Satchel Charge: play a Bomb to a battlefield"))
            return;
        RIFT_TRACE(ctx.events, "SATCHEL CHARGE: played a Bomb token");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1051;
        d.def_id = R"RB(rad-096-167)RB";
        d.name = R"RB(Satchel Charge)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-096/167)RB";
        d.collector_number = 96;
        d.artist = R"RB(Polar Engine Studio)RB";
        d.card_type = CardType::Spell;
        d.domains = {Domain::Chaos};
        d.energy_cost = 3;
        d.power_cost = 1;
        d.rarity = Rarity::Common;
        d.keywords.set(Keyword::Action);
        d.ability_text = R"RB([Action] (Play on your turn or in showdowns.)
Move a friendly unit, then play a Bomb gear token to a battlefield. (It has [Deploy]. When it dies, deal 2 to an enemy there and kill your other Bombs there.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/b07c26438f600b87c92e4ed778a1c8b073b47f5c-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1051(CardRegistry& r) {
    r.registerCard(1051, std::make_unique<SatchelCharge>());
}

}  // namespace riftbound
