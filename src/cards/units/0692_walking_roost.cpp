#include "cards/card.h"
#include "cards/card_registry.h"
#include "core/game_state.h"
#include "core/events.h"
#include "engine/effect_executor.h"
#include "cards/card_helpers.h"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace riftbound {
namespace {

class WalkingRoost : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
    // "When you play me, choose an opponent. They play a 1 [M] Bird unit token
    //  with [Deflect]." ([Deflect] on self engine-handled.) In 1v1 the chosen
    //  opponent is the single opponent; the token is theirs, at their base.
    TriggerType triggerType() const override { return TriggerType::WhenYouPlayMe; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>& /*targets*/) override {
        PlayerId opp = opponent(ctx.controller);
        KeywordSet kw; kw.set(Keyword::Deflect);
        // "They play" the token: its controller chooses where, since no place
        // is printed (CR 355.2.a). Asked as the token is played.
        // At resolution: an effect play's location is chosen as it plays (CR 420.3.b.2).
        const auto dests = tokenPlayDests(ctx.state, opp);
        if (dests.empty()) return;
        int dest = dests.front();
        if (dests.size() > 1) {
            std::vector<std::string> labels;
            for (int d : dests) labels.push_back(destLabel(d));
            const auto picked = pickValueAs(ctx, opp, "Walking Roost: where the Bird is played",
                                            labels, PromptKind::Location);
            if (!picked.has_value()) return;
            if (*picked < 0 || static_cast<size_t>(*picked) >= dests.size()) return;
            dest = dests[static_cast<size_t>(*picked)];
        }
        ctx.executor.createToken(opp, CardType::Unit, "Bird",
                                  /*might=*/1, /*tags=*/{"Bird"}, kw,
                                  destLocation(opp, dest),
                                  /*enter_ready=*/false, tokenPlayLocations(ctx.state, opp));
        RIFT_TRACE(ctx.events, "WALKING ROOST: opponent plays a 1 [M] Bird token with [Deflect]");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 692;
        d.def_id = R"RB(unl-130-219)RB";
        d.name = R"RB(Walking Roost)RB";
        d.set_code = R"RB(UNL)RB";
        d.set_name = R"RB(Unleashed)RB";
        d.public_code = R"RB(UNL-130/219)RB";
        d.collector_number = 130;
        d.artist = R"RB(Xavier Leroux)RB";
        d.card_type = CardType::Unit;
        d.domains = {Domain::Chaos};
        d.tags = {R"RB(Shadow Isles)RB"};
        d.energy_cost = 5;
        d.might = 6;
        d.deflect_value = 1;
        d.keywords.set(Keyword::Deflect);
        d.ability_text = R"RB([Deflect] (Opponents must pay [A] to choose me with a spell or ability.)
When you play me, choose an opponent. They play a 1 [M] Bird unit token with [Deflect].)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/d9b344b4b29b2baab0a1dc2e16a6e946192edaf5-744x1039.png)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_692(CardRegistry& r) {
    r.registerCard(692, std::make_unique<WalkingRoost>());
}

} // namespace riftbound
