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

class HexplosivesExpert : public LegendCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeActivate; }
    bool hasActivatedAbility() const override { return true; }
    ActivationCost getActivationCost() const override {
        return ActivationCost{.exhaust = true, .energy = 1, .power = 1,
                              .power_any_domain = true};
    }
    void onActivate(CardContext& ctx, const std::vector<GameObjectId>&) override {
        if (finalizingChoices(ctx)) return;
        // At resolution: where an effect plays a token (CR 420.3.b.2).
        if (!playBombTokens(ctx, 1, "Hexplosives Expert: play a Bomb to a battlefield"))
            return;
        RIFT_TRACE(ctx.events, "HEXPLOSIVES EXPERT: played a Bomb token");
    }

private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1096;
        d.def_id = R"RB(rad-141-167)RB";
        d.name = R"RB(Hexplosives Expert)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-141/167)RB";
        d.collector_number = 141;
        d.artist = R"RB(Envar Studio)RB";
        d.card_type = CardType::Legend;
        d.domains = {Domain::Fury, Domain::Chaos};
        d.tags = {R"RB(Yordle)RB", R"RB(Ziggs)RB"};
        d.champion_tag = R"RB(Ziggs)RB";  // Yordle is a plain tag (CR 103.3.a.2)
        d.rarity = Rarity::Rare;
        d.ability_text = R"RB([1][A], [E]: Play a Bomb gear token to a battlefield. (It has [Deploy]. When it dies, deal 2 to an enemy there and kill your other Bombs there.))RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/69899f4d5e05ff0a060b9f38894cd77f9e17d195-744x1039.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1096(CardRegistry& r) {
    r.registerCard(1096, std::make_unique<HexplosivesExpert>());
}

}  // namespace riftbound
