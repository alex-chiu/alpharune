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

class BattlePreparations : public SpellCard {
public:
    const CardDef& def() const override { return def_; }

    // "[Show Off] a gear." Hand gears and friendly gears on the board.
    bool showOffMatches(const GameState& state, PlayerId, GameObjectId id, int,
                        bool) const override {
        return state.objectExists(id) && state.getObject(id).isGear();
    }

    // "Give a unit +2 [M] this turn. If you showed off, ready up to 2 runes."
    TargetRequirements getTargetRequirements() const override {
        return TargetRequirements{.count = 1, .must_be_unit = true};
    }
    bool needsPlayTimeTarget() const override { return true; }

    void onResolve(CardContext& ctx, const std::vector<GameObjectId>& /*targets*/) override {
        auto legal = enumerateLegalTargets(ctx.state, ctx.controller);
        GameObjectId picked = pickTarget(ctx, "Battle Preparations", legal);
        if (picked == kInvalidId && ctx.state.chain.resuming.has_value() &&
            ctx.state.chain.resuming->resume_point == 7)
            return;   // waiting for the target

        // "Up to 2" is chosen as the spell resolves (CR 355.13), before the
        // +2 is applied: onResolve runs again after each of those prompts,
        // and pickTarget returns the stored target every time.
        if (showedOff(ctx.state, ctx.source)) {
            // "runes", with no "friendly" or "your": any rune on the board
            // (CR 133.3.a).
            auto readiable = [&]() {
                return boardObjects(ctx.state, [](const GameObject& obj) {
                    return obj.isRune() && obj.is_exhausted && obj.location.has_value();
                });
            };
            // At resolution: "up to 2" is chosen as the spell resolves (CR 355.13).
            const auto picks = selectSeveral(ctx, "Battle Preparations: ready a rune (up to 2)",
                                             readiable(), 2);
            if (!picks.has_value()) return;
            for (auto id : *picks) ctx.executor.readyObject(id);
        }

        if (picked != kInvalidId && ctx.state.objectExists(picked))
            ctx.executor.giveTemporaryMight(picked, 2);
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 987;
        d.def_id = R"RB(rad-032-167)RB";
        d.name = R"RB(Battle Preparations)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-032/167)RB";
        d.collector_number = 32;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Spell;
        d.domains = {Domain::Calm};
        d.energy_cost = 2;
        d.rarity = Rarity::Uncommon;
        d.keywords.set(Keyword::Reaction);
        d.keywords.set(Keyword::ShowOff);
        d.ability_text = R"RB([Reaction] (Play any time, even before spells and abilities resolve.)
[Show Off] a gear. (As you play this, you may reveal a gear from hand or pick a friendly gear.)
Give a unit +2 [M] this turn. If you showed off, ready up to 2 runes.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/9422caf2fcd4cfb346cf0dce48245ef13a77180f-744x1039.png)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_987(CardRegistry& r) {
    r.registerCard(987, std::make_unique<BattlePreparations>());
}

}  // namespace riftbound
