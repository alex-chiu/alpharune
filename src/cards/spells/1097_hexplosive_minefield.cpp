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

class HexplosiveMinefield : public SpellCard {
public:
    const CardDef& def() const override { return def_; }

    static std::vector<GameObjectId> friendlyBombs(const GameState& state, PlayerId controller) {
        return boardObjects(state, [&](const GameObject& o) {
            return o.controller == controller && isBombToken(o);
        });
    }

    bool hasLegalTargets(const GameState&, PlayerId) const override { return true; }

    // "Kill any number" is chosen as the spell is played (CR 355.13).
    unsigned choicesAtFinalization() const override { return kFinalizeResolve; }
    FinalizeChoice mayChooseAtFinalization(const GameState&, PlayerId,
                                           GameObjectId) const override {
        return FinalizeChoice::No;   // Bomb tokens, not units
    }
    void onResolve(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const auto picks = selectSeveralTargets(*this, ctx,
            "Hexplosive Minefield: kill a friendly Bomb token",
            friendlyBombs(ctx.state, ctx.controller));
        if (!picks.has_value()) return;
        if (finalizingChoices(ctx)) return;   // choices end here (CR 355)

        std::vector<GameObjectId> killing;
        for (auto id : *picks) {
            if (!ctx.state.objectExists(id)) continue;
            const auto& obj = ctx.state.getObject(id);
            if (!obj.location.has_value() || obj.controller != ctx.controller || !isBombToken(obj))
                continue;
            killing.push_back(id);
        }
        int killed = 0;
        if (!killing.empty()) {
            DeathBatch batch(ctx.executor, killing);
            for (auto id : killing) {
                ctx.executor.killObject(id);
                if (!ctx.state.objectExists(id) || !ctx.state.getObject(id).location.has_value())
                    ++killed;
            }
        }
        RIFT_TRACE(ctx.events, "HEXPLOSIVE MINEFIELD: killed " + std::to_string(killed) +
                             " Bomb token(s)");
        if (killed <= 0) return;
        // "At end of turn, play that many Bomb tokens to a single battlefield."
        // The spell is in the trash by then, so the delayed ability is not
        // about a board object (DelayedAbility::subject stays none). The count
        // travels as ability_index.
        DelayedAbility da;
        da.source = ctx.source;
        da.card_def_id = cardDefId();
        da.controller = ctx.controller;
        da.trigger = TriggerType::AtEndOfTurn;
        da.expires_on_turn = ctx.state.turn.turn_number;
        da.ability_index = killed;
        ctx.state.delayed_abilities.push_back(da);
    }

    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (ctx.firing_trigger != TriggerType::AtEndOfTurn) return;
        const auto& ri = ctx.state.chain.resuming;
        if (!ri.has_value()) return;
        const int n = ri->ability_index;
        if (n <= 0) return;
        // At resolution: where an effect plays a token (CR 420.3.b.2).
        if (!playBombTokens(ctx, n, "Hexplosive Minefield: play Bombs to a single battlefield"))
            return;
        RIFT_TRACE(ctx.events, "HEXPLOSIVE MINEFIELD: played " + std::to_string(n) +
                             " Bomb token(s) at end of turn");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1097;
        d.def_id = R"RB(rad-142-167)RB";
        d.name = R"RB(Hexplosive Minefield)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-142/167)RB";
        d.collector_number = 142;
        d.artist = R"RB(Luscinia Studio)RB";
        d.card_type = CardType::Spell;
        d.super_type = SuperType::Signature;
        d.domains = {Domain::Fury, Domain::Chaos};
        d.tags = {R"RB(Ziggs)RB"};
        d.energy_cost = 2;
        d.power_cost = 1;
        d.rarity = Rarity::Epic;
        d.keywords.set(Keyword::Action);
        d.ability_text = R"RB([Action] (Play on your turn or in showdowns.)
Kill any number of friendly Bomb tokens. At end of turn, play that many Bomb tokens to a single battlefield.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/65b599befcc6ed873de0e7965bf497a805505327-744x1040.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1097(CardRegistry& r) {
    r.registerCard(1097, std::make_unique<HexplosiveMinefield>());
}

}  // namespace riftbound
