#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/deck_ops.h"
#include "engine/effect_executor.h"
#include "engine/knowledge_tracker.h"
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class ScrutinizingScope : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    bool hasActivatedAbility() const override { return true; }
    ActivationCost getActivationCost() const override {
        return ActivationCost{.exhaust = true, .energy = 1};
    }
    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        // At resolution: choose an opponent, then they guess a card type (CR 355.10.e).
        const PlayerId opp = opponent(ctx.controller);
        auto chosen = pickValueAs(ctx, ctx.controller, "Scrutinizing Scope: choose an opponent",
                                  {std::string(toString(opp))});
        if (!chosen.has_value()) return;
        auto guess = pickValueAs(ctx, opp, "Scrutinizing Scope: guess a card type",
                                 {"Unit", "Gear", "Spell"}, PromptKind::Mode);
        if (!guess.has_value()) return;

        auto& deck = ctx.state.player(ctx.controller).main_deck;
        if (deck.empty()) return;
        const GameObjectId top = deck.back();
        ctx.executor.lookBeforeReveal(ctx.controller);
        if (!ctx.executor.seenOnTopOfDeck(ctx.controller, top)) return;
        auto& obj = ctx.state.getObject(top);
        ctx.events.emit(CardRevealedEvent{
            top, obj.card_def_id, obj.owner, /*revealed_to_all=*/true,
            ctx.controller, ZoneType::MainDeck});
        CardType guessed = CardType::Unit;
        if (*guess == 1) guessed = CardType::Gear;
        if (*guess == 2) guessed = CardType::Spell;
        deck::takeTop(ctx.state, ctx.controller, deck::Place::Held, knowledge::everyone());
        if (obj.card_type == guessed) {
            ctx.executor.recycleCards(ctx.controller, {top});
            RIFT_TRACE(ctx.events, "SCRUTINIZING SCOPE: guess matched -> recycle");
        } else {
            ctx.executor.drawHeldCard(ctx.controller, top, /*seen_by_all=*/true);
            RIFT_TRACE(ctx.events, "SCRUTINIZING SCOPE: guess missed -> draw");
        }
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1019;
        d.def_id = R"RB(rad-064-167)RB";
        d.name = R"RB(Scrutinizing Scope)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-064/167)RB";
        d.collector_number = 64;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Mind};
        d.energy_cost = 2;
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB([1], [E]: Choose an opponent. They guess a card type. Reveal the top card of your Main Deck. If it has that type, recycle it. Otherwise, draw it. (Unit, gear, and spell are types.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/6a028fc372c14dda73864aba3d3e84063f6da98d-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1019(CardRegistry& r) {
    r.registerCard(1019, std::make_unique<ScrutinizingScope>());
}

}  // namespace riftbound
