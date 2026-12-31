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

class ClangingSentry : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
    // "Your Mechs have [Disarm]." Each Sentry is its own source, so two copies
    // give Disarm 2 (CR 831). The keyword is not printed on the card: a
    // Clanging Sentry has it because it is one of your Mechs.
    void applyPassiveAura(GameState& state, PlayerId controller) const override {
        forEachSelfOnce(*this, state, controller, [&](GameObjectId self_id, GameObject& self) {
            if (!self.location.has_value()) return;
            for (auto& [uid, u] : state.objects.onBoard()) {
                if (!u.isUnit() || u.controller != controller || !u.location.has_value())
                    continue;
                if (!hasTag(u, "Mech")) continue;
                auraKeyword(u, self_id, Keyword::Disarm, 1);
            }
        });
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1010;
        d.def_id = R"RB(rad-055-167)RB";
        d.name = R"RB(Clanging Sentry)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-055/167)RB";
        d.collector_number = 55;
        d.artist = R"RB(Kudos Productions)RB";
        d.card_type = CardType::Unit;
        d.domains = {Domain::Mind};
        d.tags = {R"RB(Piltover)RB", R"RB(Mech)RB"};
        d.energy_cost = 3;
        d.might = 2;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(Your Mechs have [Disarm]. (When each of us attacks, give an enemy unit there -1 [M] this turn.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/5d4c22ef863e041887a00d34b2dae1f3ce658326-744x1039.png?accountingTag=RB)RB";
        return d;
    }();
};

}  // anonymous namespace

void register_card_1010(CardRegistry& r) {
    r.registerCard(1010, std::make_unique<ClangingSentry>());
}

}  // namespace riftbound
