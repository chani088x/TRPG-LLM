#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "../vendor/doctest/doctest/doctest.h"

#include "../combat_definition_normalizer.hpp"
#include "../combat_definition_validator.hpp"
#include "../event_semantic_validator.hpp"
#include "../event_normalizer.hpp"
#include "../quest_state.hpp"
#include "../story_state.hpp"
#include "../tagged_parser.hpp"
#include "../tier_mapper.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

TEST_CASE("tagged parser reads multiple sections and key value styles") {
    const std::string raw = R"([EVENT]
title=핏빛 흔적의 발견
category: discovery
subtype=discovery
story=붉은 안개가 짙어진다.
[/EVENT]
[ITEM]
name=낡은 은빛 단검
type=weapon
rarity=common
application=none
stat=attack
delta=5
duration_turns=0
summary=날카로운 단검입니다.
[/ITEM]
)";

    const std::vector<TaggedSection> sections = parse_tagged_sections(raw);
    REQUIRE(sections.size() == 2);

    const std::string event_name = "EVENT";
    const TaggedSection& event_section = require_single_section(sections, event_name);
    CHECK(require_field(event_section, "title") == "핏빛 흔적의 발견");
    CHECK(require_field(event_section, "category") == "discovery");

    const std::vector<const TaggedSection*> item_sections = collect_sections(sections, "ITEM");
    REQUIRE(item_sections.size() == 1);
    CHECK(require_field(*item_sections.front(), "application") == "none");
}

TEST_CASE("tagged parser reports mismatched closing tags") {
    const std::string raw = R"([EVENT]
title=불길한 낌새
[/ITEM]
)";

    CHECK_THROWS_WITH_AS(parse_tagged_sections(raw),
                         doctest::Contains("Mismatched closing tag"),
                         std::runtime_error);
}

TEST_CASE("event normalization handles common llm drift values") {
    CHECK(normalize_item_type("quest_item") == "key");
    CHECK(normalize_application("none", "weapon", "attack", 5) == "persistent");
    CHECK(normalize_application("none", "key", "none", 0) == "progression");
    CHECK(normalize_application("none", "consumable", "hp", 20) == "instant");
    CHECK(normalize_subtype("environmental") == "discovery");
}

TEST_CASE("semantic validator upgrades monster events to combat semantics") {
    GeneratedEvent generated_event;
    generated_event.event.title = "핏빛 추격";
    generated_event.event.category = "non_combat";
    generated_event.event.subtype = "discovery";

    EncounterDefinition encounter;
    encounter.encounter_id = "encounter_1";
    encounter.primary_monster.id = "monster_1";
    encounter.primary_monster.monster_name = "안개의 추격자";
    generated_event.encounter = encounter;

    EventSemanticValidator validator;
    const SemanticValidationResult result = validator.validate_and_repair(generated_event);

    CHECK(result.event.event.category == "combat");
    CHECK(result.event.event.subtype == "monster");
    CHECK(result.repairs.size() == 2);
}

TEST_CASE("combat definition validator repairs boss encounter tags and attack tier defaults") {
    EncounterDefinition encounter;
    encounter.encounter_id = "encounter_1";
    encounter.primary_monster.id = "monster_1";
    encounter.primary_monster.monster_name = "붉은 집행관";
    encounter.primary_monster.monster_type = "의식 심판자";
    encounter.primary_monster.role = normalize_monster_role("controller");
    encounter.primary_monster.content_rarity = "rare";
    encounter.primary_monster.threat_level = "boss";
    encounter.primary_monster.flavor_description = "봉쇄형 적";
    encounter.primary_monster.intro_line = "차가운 시선이 내려앉는다.";
    encounter.primary_monster.hp_tier = "high";
    encounter.primary_monster.attack_tier = "high";
    encounter.primary_monster.defense_tier = "medium";
    encounter.primary_monster.speed_tier = "medium";
    encounter.primary_monster.skills.push_back(SkillDefinition {
        "skill_1", "심판의 낙인", "attack", "single", "none", "mark", "medium", "none", "표식을 남긴다."
    });

    CombatDefinitionValidator validator;
    const CombatDefinitionValidationResult result = validator.validate_and_repair(encounter);

    CHECK(result.encounter.primary_monster.skills.front().power_tier == "medium");
    CHECK(std::find(result.encounter.encounter_tags.begin(), result.encounter.encounter_tags.end(), "boss") !=
          result.encounter.encounter_tags.end());
}

TEST_CASE("tier mapper resolves combat setup from tier-based encounter") {
    EncounterDefinition encounter;
    encounter.encounter_id = "encounter_1";
    encounter.primary_monster.id = "monster_1";
    encounter.primary_monster.monster_name = "안개의 추격자";
    encounter.primary_monster.monster_type = "안개에 물든 인간";
    encounter.primary_monster.role = "skirmisher";
    encounter.primary_monster.content_rarity = "uncommon";
    encounter.primary_monster.threat_level = "elite";
    encounter.primary_monster.flavor_description = "기습형 적";
    encounter.primary_monster.intro_line = "안개 속에서 튀어나온다.";
    encounter.primary_monster.hp_tier = "low";
    encounter.primary_monster.attack_tier = "medium";
    encounter.primary_monster.defense_tier = "low";
    encounter.primary_monster.speed_tier = "high";
    encounter.primary_monster.skills.push_back(SkillDefinition {
        "skill_1", "안개 베기", "attack", "single", "medium", "none", "short", "none", "빠르게 베어낸다."
    });

    PlayerState player;
    player.id = "player_1";
    player.name = "방랑자";
    player.level = 2;

    const RuntimeCombatSetup setup = resolve_runtime_combat_setup(encounter, player, 2);
    CHECK(setup.enemy_stats.max_hp > 0);
    CHECK(setup.enemy_stats.attack > 0);
    CHECK(setup.enemy_skills.size() == 1);
    CHECK(setup.enemy_skills.front().cooldown_rounds == 2);
}

TEST_CASE("quest state tracks act objective and clue progression") {
    StoryState story_state = StoryState::create_default();
    QuestState quest_state = QuestState::create_default(story_state);

    GeneratedEvent discovery_event;
    discovery_event.event.title = "은빛 흔적의 발견";
    discovery_event.event.description = "은빛 흔적이 새로운 단서를 남긴다.";
    discovery_event.event.category = "non_combat";
    discovery_event.event.subtype = "discovery";
    discovery_event.event.turn = 1;

    const QuestUpdate update_1 =
        quest_state.register_event(discovery_event, "망각의 갈림길", story_state);

    CHECK(quest_state.active_objective_count() >= 3);
    CHECK_FALSE(update_1.opened_objective_ids.empty());
    CHECK(quest_state.primary_objective_title().find("Act 1") != std::string::npos);

    discovery_event.event.is_checkpoint = true;
    discovery_event.event.turn = 3;
    discovery_event.items.push_back(ItemData {
        "부서진 은빛 펜던트",
        "key",
        EffectData {"progression", "progress", 0, 0, "진행 상태에 영향을 줍니다."},
        "uncommon"
    });
    story_state.register_event(discovery_event, "망각의 갈림길");

    const QuestUpdate update_2 =
        quest_state.register_event(discovery_event, "망각의 갈림길", story_state);

    CHECK_FALSE(update_2.completed_objective_ids.empty());
    CHECK(quest_state.primary_objective_title().find("Act 2") != std::string::npos);
}
