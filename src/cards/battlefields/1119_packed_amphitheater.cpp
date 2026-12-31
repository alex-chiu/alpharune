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

class PackedAmphitheater : public BattlefieldCard {
public:
    const CardDef& def() const override { return def_; }
    void applyPassiveAura(GameState& state, PlayerId) const override {
        for (const auto& bf : state.battlefields) {
            if (!state.objectExists(bf.card_object_id)) continue;
            if (state.getObject(bf.card_object_id).card_def_id != cardDefId()) continue;
            for (auto& [uid, u] : state.objects.onBoard()) {
                if (!u.isUnit() || !u.isChampion()) continue;
                auto ubf = u.battlefieldId();
                if (!ubf || *ubf != bf.id) continue;
                if (hasAuraFrom(u, bf.card_object_id)) continue;
                GameObject::AuraEffect ae;
                ae.source = bf.card_object_id;
                ae.might_bonus = 1;
                u.aura_effects.push_back(ae);
            }
        }
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1119;
        d.def_id = R"RB(rad-164-167)RB";
        d.name = R"RB(Packed Amphitheater)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-164/167)RB";
        d.collector_number = 164;
        d.artist = R"RB(Grafit Studio)RB";
        d.card_type = CardType::Battlefield;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(Champion units here have +1 [M].)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/f4b396780dd7a5aa1be43f763265f308ee0fe665-1039x744.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1119(CardRegistry& r) {
    r.registerCard(1119, std::make_unique<PackedAmphitheater>());
}

}  // namespace riftbound
