#include "cards/card.h"
#include "cards/card_helpers.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace riftbound {
namespace {

/// Printed Energy cost of a registered card. Show Off matching has no
/// CardDB; a process-wide registry is loaded once and only read after that.
int printedEnergyCost(CardDefId id) {
    if (id == kInvalidId) return 0;
    static CardRegistry registry;
    static std::once_flag loaded;
    std::call_once(loaded, [] { registry.loadAll(); });
    const CardDef* def = registry.classDef(id);
    return def ? def->energy_cost : 0;
}

class RousingDisplay : public SpellCard {
public:
    const CardDef& def() const override { return def_; }

    // "[Show Off] a card with Energy cost [7] or more." Tokens are not cards.
    bool showOffMatches(const GameState& state, PlayerId, GameObjectId id, int,
                        bool) const override {
        if (!state.objectExists(id)) return false;
        const auto& obj = state.getObject(id);
        if (obj.isToken()) return false;
        return printedEnergyCost(obj.card_def_id) >= 7;
    }

    // "Play two 1 [M] Recruit unit tokens to your base. If you showed off,
    // play four to your base instead." The location is named, so it is not
    // a choice (CR 420.3.b.1).
    void onResolve(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const int n = showedOff(ctx.state, ctx.source) ? 4 : 2;
        const LocationId base{BaseLocation{ctx.controller}};
        for (int i = 0; i < n; ++i) {
            ctx.executor.createToken(ctx.controller, CardType::Unit, "Recruit",
                                     1, {"Recruit"}, KeywordSet{}, base,
                                     /*enter_ready=*/false, {}, /*token_card=*/954);
        }
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1082;
        d.def_id = R"RB(rad-127-167)RB";
        d.name = R"RB(Rousing Display)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-127/167)RB";
        d.collector_number = 127;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Spell;
        d.domains = {Domain::Order};
        d.energy_cost = 5;
        d.rarity = Rarity::Uncommon;
        d.keywords.set(Keyword::ShowOff);
        d.ability_text = R"RB([Show Off] a card with Energy cost [7] or more. (As you play this, you may reveal such a card from hand or pick a friendly one.)
Play two 1 [M] Recruit unit tokens to your base. If you showed off, play four to your base instead.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/18aa7cab082fd0e293260bcf480a1a76d12b64d9-744x1039.png)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_1082(CardRegistry& r) {
    r.registerCard(1082, std::make_unique<RousingDisplay>());
}

}  // namespace riftbound
