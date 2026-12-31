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

class RuinedMonastery : public BattlefieldCard {
public:
    const CardDef& def() const override { return def_; }
    unsigned choicesAtFinalization() const override { return kFinalizeTrigger; }
    TriggerType triggerType() const override { return TriggerType::WhenYouConquerHere; }
    void onTrigger(CardContext& ctx, const std::vector<GameObjectId>&) override {
        const int conf = confirmOptional(ctx,
            "Ruined Monastery: discard 1 and channel 1 rune exhausted?",
            [&]() { return !ctx.state.player(ctx.controller).hand.empty(); });
        if (conf < 1) return;
        if (finalizingChoices(ctx)) return;
        // At resolution: the discard is chosen from a hidden hand (CR 355.10.a).
        // confirmOptional leaves resume_point at 2, so this discard uses 3/4.
        auto& ri = ctx.state.chain.resuming.value();
        auto& hand = ctx.state.player(ctx.controller).hand;
        if (ri.resume_point == 2) {
            if (hand.empty()) return;
            std::vector<Intent> choices;
            for (auto cid : hand) {
                Intent c;
                c.type = IntentType::MakeChoice;
                c.player = ctx.controller;
                c.chosen_objects = {cid};
                choices.push_back(std::move(c));
            }
            ctx.executor.requestChoice(ctx.controller, std::move(choices),
                                       "Ruined Monastery: discard 1", PromptKind::Discard);
            ri.resume_point = 3;
            return;
        }
        if (ri.resume_point == 3) {
            auto choice = ctx.executor.takeChoice();
            if (choice && !choice->chosen_objects.empty())
                ctx.executor.applyDiscard(ctx.controller, choice->chosen_objects[0]);
            ctx.executor.channelRunes(ctx.controller, 1, /*enter_exhausted=*/true);
            RIFT_TRACE(ctx.events, "RUINED MONASTERY: discarded 1, channeled 1 rune exhausted");
        }
    }
private:
    const CardDef def_ = [] {
        CardDef d;
        d.id = 1121;
        d.def_id = R"RB(rad-166-167)RB";
        d.name = R"RB(Ruined Monastery)RB";
        d.set_code = R"RB(RAD)RB";
        d.set_name = R"RB(Radiance)RB";
        d.public_code = R"RB(RAD-166/167)RB";
        d.collector_number = 166;
        d.artist = R"RB(Grafit Studio)RB";
        d.card_type = CardType::Battlefield;
        d.rarity = Rarity::Uncommon;
        d.ability_text = R"RB(When you conquer here, you may discard 1 and channel 1 rune exhausted.)RB";
        d.image_url = R"RB(https://cmsassets.rgpub.io/sanity/images/dsfx7636/game_data_live/2d756c5198dafb151f51cceca4f11824575960cd-1039x744.png)RB";
        return d;
    }();
};

}  // namespace

void register_card_1121(CardRegistry& r) {
    r.registerCard(1121, std::make_unique<RuinedMonastery>());
}

}  // namespace riftbound
