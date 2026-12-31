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

class CommandAttack : public SpellCard {
public:
    const CardDef& def() const override { return def_; }

    static std::vector<int> battlefieldDests(const GameState& state, const GameObject& gear) {
        std::vector<int> out;
        for (int d : moveDests(state, gear))
            if (d > 0) out.push_back(d);
        return out;
    }
    static std::vector<GameObjectId> movableDeployGear(const GameState& state, PlayerId controller) {
        return boardObjects(state, [&](const GameObject& o) {
            return o.isGear() && o.controller == controller && o.hasKeyword(Keyword::Deploy) &&
                   !battlefieldDests(state, o).empty();
        });
    }

    // Mode 2 needs nothing on the board, so the spell is always playable.
    bool hasLegalTargets(const GameState&, PlayerId) const override { return true; }

    // The mode, and for mode 1 the gear and its battlefield, are chosen as
    // the spell is played (CR 355). The look is at resolution (hidden zone).
    unsigned choicesAtFinalization() const override { return kFinalizeResolve; }
    FinalizeChoice mayChooseAtFinalization(const GameState&, PlayerId,
                                           GameObjectId) const override {
        return FinalizeChoice::No;   // a gear, not a unit
    }
    void onResolve(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto gears = movableDeployGear(ctx.state, ctx.controller);
        const uint32_t mask = (gears.empty() ? 0u : 1u) | 2u;
        const int mode = pickMode(ctx, "Command: Attack", 2,
                                  {"Move a friendly gear with Deploy to a battlefield",
                                   "Look at the top 5 of your Main Deck"},
                                  mask);
        if (mode < 0) return;

        GameObjectId gear = kInvalidId;
        int dest = -2;
        if (mode == 0) {
            gear = pickTarget(ctx, "Command: Attack: move a friendly Deploy gear", gears);
            if (gear == kInvalidId && ctx.state.chain.resuming.has_value() &&
                ctx.state.chain.resuming->resume_point == 7)
                return;
            if (gear != kInvalidId && ctx.state.objectExists(gear) &&
                ctx.state.getObject(gear).location.has_value()) {
                dest = pickCodedDest(ctx, "Command: Attack: move it to a battlefield",
                                     battlefieldDests(ctx.state, ctx.state.getObject(gear)),
                                     /*slot=*/22);
                if (dest == -1) return;
            }
        }
        if (finalizingChoices(ctx)) return;   // choices end here (CR 355)

        if (mode == 0) {
            if (gear == kInvalidId || dest < 1) return;
            if (!ctx.state.objectExists(gear) || !ctx.state.getObject(gear).location.has_value())
                return;
            moveTo(ctx, gear, dest);
            RIFT_TRACE(ctx.events, "COMMAND: ATTACK: moved " + ctx.state.getObject(gear).name +
                                " to " + destLabel(dest));
            return;
        }

        // "Look at the top 5 cards of your Main Deck. You may reveal a gear
        // from among them and draw it. Recycle the rest."
        const auto& ps = ctx.state.player(ctx.controller);
        std::vector<GameObjectId> looked;
        for (auto it = ps.main_deck.rbegin();
             it != ps.main_deck.rend() && looked.size() < 5; ++it)
            if (ctx.state.objectExists(*it)) looked.push_back(*it);
        for (auto id : looked) knowledge::shown(ctx.state, id, knowledge::only(ctx.controller));
        looked.erase(std::remove_if(looked.begin(), looked.end(), [&](GameObjectId id) {
            return !ctx.executor.seenOnTopOfDeck(ctx.controller, id);
        }), looked.end());
        auto gearsAmong = [&]() {
            std::vector<GameObjectId> out;
            for (auto id : looked)
                if (ctx.state.objectExists(id) && ctx.state.getObject(id).isGear())
                    out.push_back(id);
            return out;
        };
        // At resolution: a spell's "may" (CR 355.12).
        const int conf = confirmOptional(ctx, "Command: Attack: reveal a gear from the top 5 and draw it?",
                                         [&]() { return !gearsAmong().empty(); });
        if (conf == -1) return;
        GameObjectId drafted = kInvalidId;
        if (conf == 1) {
            // At resolution: a card in a hidden zone is not a target (CR 355.10.a).
            drafted = pickUnseenCard(ctx, "Command: Attack: choose a gear to draw", gearsAmong());
            if (drafted == kInvalidId && ctx.state.chain.resuming.has_value() &&
                ctx.state.chain.resuming->resume_point == 7)
                return;
        }
        const std::vector<GameObjectId> original_top = looked;
        if (drafted != kInvalidId) {
            auto& drafted_obj = ctx.state.getObject(drafted);
            ctx.executor.lookBeforeReveal(ctx.controller);
            ctx.events.emit(CardRevealedEvent{
                /*card=*/drafted,
                /*card_def_id=*/drafted_obj.card_def_id,
                /*owner=*/drafted_obj.owner,
                /*revealed_to_all=*/true,
                /*revealed_to=*/ctx.controller,
                /*source_zone=*/ZoneType::MainDeck,
            });
            deck::take(ctx.state, drafted, deck::Place::Held, knowledge::everyone(),
                       /*slot_public=*/false);
            ctx.executor.drawHeldCard(ctx.controller, drafted, /*seen_by_all=*/true);
            RIFT_TRACE(ctx.events, "COMMAND: ATTACK: drafted gear " + drafted_obj.name);
        }
        std::vector<GameObjectId> rest;
        for (auto id : original_top) {
            if (id == drafted) continue;
            deck::take(ctx.state, id, deck::Place::Held, knowledge::only(ctx.controller),
                       /*slot_public=*/false);
            rest.push_back(id);
        }
        if (!rest.empty()) ctx.executor.recycleCards(ctx.controller, rest);
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 988;
        d.def_id = R"RB(rad-033-167)RB";
        d.name = R"RB(Command: Attack)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-033/167)RB";
        d.collector_number = 33;
        d.artist = R"RB(Yean Art Studio)RB";
        d.card_type = CardType::Spell;
        d.domains = {Domain::Calm};
        d.energy_cost = 1;
        d.power_cost = 1;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(Choose one —
Move a friendly gear with [Deploy] to a battlefield.
Look at the top 5 cards of your Main Deck. You may reveal a gear from among them and draw it. Recycle the rest.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/b025756992e22af480902e13b01e25acbc747221-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_988(CardRegistry& r) {
    r.registerCard(988, std::make_unique<CommandAttack>());
}

}  // namespace riftbound
