#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/deck_ops.h"
#include "engine/effect_executor.h"
#include "engine/knowledge_tracker.h"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class MechanicalBandit : public GearCard {
public:
    const CardDef& def() const override { return def_; }
    TriggerType triggerType() const override { return TriggerType::AtStartOfBeginning; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        struct Revealed {
            PlayerId owner;
            GameObjectId card;
            int energy;
        };
        std::vector<Revealed> revealed;
        for (PlayerId p : {PlayerId::Player1, PlayerId::Player2}) {
            auto& deck = ctx.state.player(p).main_deck;
            if (deck.empty()) continue;
            const GameObjectId top = deck.back();
            ctx.executor.lookBeforeReveal(p);
            if (!ctx.executor.seenOnTopOfDeck(p, top)) continue;
            auto& obj = ctx.state.getObject(top);
            ctx.events.emit(CardRevealedEvent{
                top, obj.card_def_id, obj.owner, /*revealed_to_all=*/true,
                p, ZoneType::MainDeck});
            int energy = 0;
            if (obj.card_def_id != kInvalidId)
                energy = ctx.executor.cardDB().get(obj.card_def_id).energy_cost;
            revealed.push_back({p, top, energy});
        }
        if (revealed.empty()) return;
        int lowest = revealed.front().energy;
        for (const auto& r : revealed) lowest = std::min(lowest, r.energy);

        GameObjectId mine = kInvalidId;
        for (const auto& r : revealed)
            if (r.owner == ctx.controller) mine = r.card;

        const bool draw_mine = mine != kInvalidId &&
            ctx.state.getObject(mine).card_def_id != kInvalidId &&
            [&] {
                for (const auto& r : revealed)
                    if (r.card == mine) return r.energy == lowest;
                return false;
            }();

        if (draw_mine) {
            deck::takeTop(ctx.state, ctx.controller, deck::Place::Held, knowledge::everyone());
            ctx.executor.drawHeldCard(ctx.controller, mine, /*seen_by_all=*/true);
        }
        std::vector<GameObjectId> rest;
        for (const auto& r : revealed) {
            if (draw_mine && r.card == mine) continue;
            if (!ctx.state.objectExists(r.card)) continue;
            if (ctx.state.getObject(r.card).zone != ZoneType::MainDeck) continue;
            deck::takeTop(ctx.state, r.owner, deck::Place::Held, knowledge::everyone());
            rest.push_back(r.card);
        }
        if (!rest.empty()) ctx.executor.recycleCards(ctx.controller, rest);
        RIFT_TRACE(ctx.events, "MECHANICAL BANDIT: revealed tops; " +
                            std::string(draw_mine ? "drew yours" : "did not draw"));
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1066;
        d.def_id = R"RB(rad-111-167)RB";
        d.name = R"RB(Mechanical Bandit)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-111/167)RB";
        d.collector_number = 111;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Gear;
        d.domains = {Domain::Chaos};
        d.energy_cost = 4;
        d.power_cost = 1;
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB(At the start of your Beginning Phase, each player reveals the top card of their Main Deck. If you revealed a card with the lowest Energy cost, draw it. Recycle the rest.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/cb2a419b61b6f1e6d138c3c3b07b393a4037237b-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // namespace

void register_card_1066(CardRegistry& r) {
    r.registerCard(1066, std::make_unique<MechanicalBandit>());
}

}  // namespace riftbound
