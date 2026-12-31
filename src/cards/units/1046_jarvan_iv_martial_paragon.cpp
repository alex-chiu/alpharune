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

class JarvanIvMartialParagon : public UnitCard {
public:
    const CardDef& def() const override { return def_; }
    // "Your gear with [Deploy] have [Action]." Hand cards are not aura
    // recipients, so the grant is a player flag the showdown generator reads.
    void applyPassiveAura(GameState& state, PlayerId controller) const override {
        forEachSelfOnce(*this, state, controller, [&](GameObjectId, GameObject& self) {
            if (self.location.has_value())
                state.player(controller).deploy_gear_have_action = true;
        });
    }
    TriggerType triggerType() const override { return TriggerType::WhenIConquer; }
    // "if there is a friendly gear with [Deploy] here" is judged when the
    // conquer happens (CR 383.2.a.1).
    bool triggerCondition(const GameState& state, GameObjectId source, PlayerId controller,
                          TriggerType trigger, GameObjectId) const override {
        if (trigger != TriggerType::WhenIConquer) return true;
        if (!state.objectExists(source)) return false;
        const auto here = state.getObject(source).battlefieldId();
        if (!here.has_value()) return false;
        for (const auto& [id, obj] : state.objects.onBoard()) {
            if (!obj.isGear() || obj.controller != controller) continue;
            if (!obj.hasKeyword(Keyword::Deploy)) continue;
            if (obj.battlefieldId() == here) return true;
        }
        return false;
    }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        ctx.executor.channelRunes(ctx.controller, 1, /*enter_exhausted=*/true);
        RIFT_TRACE(ctx.events, "JARVAN IV, MARTIAL PARAGON: channeled 1 rune exhausted");
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1046;
        d.def_id = R"RB(rad-091-167)RB";
        d.name = R"RB(Jarvan IV, Martial Paragon)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-091/167)RB";
        d.collector_number = 91;
        d.artist = R"RB(JunHuan)RB";
        d.card_type = CardType::Unit;
        d.super_type = SuperType::Champion;
        d.domains = {Domain::Body};
        d.tags = {R"RB(Jarvan IV)RB", R"RB(Demacia)RB"};
        d.energy_cost = 4;
        d.power_cost = 1;
        d.might = 4;
        d.rarity = Rarity::Epic;
        d.ability_text = R"RB(Your gear with [Deploy] have [Action]. (They can be played on your turn or in showdowns.)
When I conquer, if there is a friendly gear with [Deploy] here, channel 1 rune exhausted.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/8edacba51db193506e13e1afb6a8509256cdf55c-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1046(CardRegistry& r) {
    r.registerCard(1046, std::make_unique<JarvanIvMartialParagon>());
}

}  // namespace riftbound
