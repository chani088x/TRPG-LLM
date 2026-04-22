#include "event_generator.hpp"

#include "combat_definition_normalizer.hpp"
#include "event_normalizer.hpp"
#include "language_policy.hpp"
#include "logging.hpp"

#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

const std::set<std::string>& valid_categories() {
    static const std::set<std::string> values {"combat", "non_combat"};
    return values;
}

const std::set<std::string>& valid_subtypes() {
    static const std::set<std::string> values {"monster", "discovery", "npc", "trap", "rest", "treasure"};
    return values;
}

const std::set<std::string>& valid_item_types() {
    static const std::set<std::string> values {"weapon", "armor", "consumable", "key"};
    return values;
}

const std::set<std::string>& valid_rarities() {
    static const std::set<std::string> values {"common", "uncommon", "rare"};
    return values;
}

const std::set<std::string>& valid_effect_applications() {
    static const std::set<std::string> values {"instant", "temporary", "persistent", "progression"};
    return values;
}

const std::set<std::string>& valid_effect_stats() {
    static const std::set<std::string> values {"hp", "attack", "defense", "accuracy", "mana", "progress", "none"};
    return values;
}

const std::set<std::string>& valid_monster_types() {
    static const std::set<std::string> values {"humanoid", "beast", "undead", "corrupted", "spirit"};
    return values;
}

const std::set<std::string>& valid_encounter_tags() {
    static const std::set<std::string> values {"solo", "group", "boss", "ambush", "pursuit", "ritual"};
    return values;
}

const std::set<std::string>& valid_terrain_tags() {
    static const std::set<std::string> values {"ruins", "fog", "forest", "road", "corridor", "shrine"};
    return values;
}

const std::set<std::string>& valid_affinity_tags() {
    static const std::set<std::string> values {"fire", "ice", "light", "dark", "steel", "bleed", "poison", "stagger"};
    return values;
}

const std::set<std::string>& valid_scene_line_types() {
    static const std::set<std::string> values {"narration", "action", "dialogue", "thought"};
    return values;
}

const std::set<std::string>& valid_scene_only_line_types() {
    static const std::set<std::string> values {"narration", "action", "thought"};
    return values;
}

const std::set<std::string>& valid_conversation_line_types() {
    static const std::set<std::string> values {"dialogue", "action", "thought"};
    return values;
}

simple_json::Value string_schema() {
    return simple_json::Value(simple_json::Value::Object {{"type", "string"}});
}

simple_json::Value integer_schema() {
    return simple_json::Value(simple_json::Value::Object {{"type", "integer"}});
}

simple_json::Value boolean_schema() {
    return simple_json::Value(simple_json::Value::Object {{"type", "boolean"}});
}

simple_json::Value string_array_schema() {
    simple_json::Value::Object items;
    items["type"] = "string";
    simple_json::Value::Object schema;
    schema["type"] = "array";
    schema["items"] = items;
    return schema;
}

simple_json::Value enum_array_schema(std::initializer_list<const char*> values,
                                     int min_items = 0,
                                     int max_items = 2) {
    simple_json::Value::Array enum_values;
    for (const char* value : values) {
        enum_values.emplace_back(value);
    }

    simple_json::Value::Object items;
    items["type"] = "string";
    items["enum"] = enum_values;

    simple_json::Value::Object schema;
    schema["type"] = "array";
    schema["items"] = items;
    schema["minItems"] = min_items;
    schema["maxItems"] = max_items;
    return schema;
}

simple_json::Value enum_schema(std::initializer_list<const char*> values) {
    simple_json::Value::Array array;
    for (const char* value : values) {
        array.emplace_back(value);
    }
    simple_json::Value::Object schema;
    schema["type"] = "string";
    schema["enum"] = array;
    return schema;
}

simple_json::Value build_event_format_schema() {
    using Object = simple_json::Value::Object;
    using Array = simple_json::Value::Array;

    Object scene_line_properties;
    scene_line_properties["speaker"] = string_schema();
    scene_line_properties["line_type"] = enum_schema({"narration", "action", "thought"});
    scene_line_properties["text"] = string_schema();

    Array scene_line_required;
    scene_line_required.emplace_back("speaker");
    scene_line_required.emplace_back("line_type");
    scene_line_required.emplace_back("text");

    Object scene_line_schema;
    scene_line_schema["type"] = "object";
    scene_line_schema["properties"] = scene_line_properties;
    scene_line_schema["required"] = scene_line_required;

    Object conversation_line_properties;
    conversation_line_properties["speaker"] = string_schema();
    conversation_line_properties["line_type"] = enum_schema({"dialogue", "action", "thought"});
    conversation_line_properties["text"] = string_schema();

    Array conversation_line_required;
    conversation_line_required.emplace_back("speaker");
    conversation_line_required.emplace_back("line_type");
    conversation_line_required.emplace_back("text");

    Object conversation_line_schema;
    conversation_line_schema["type"] = "object";
    conversation_line_schema["properties"] = conversation_line_properties;
    conversation_line_schema["required"] = conversation_line_required;

    Object response_option_properties;
    response_option_properties["id"] = string_schema();
    response_option_properties["label"] = string_schema();
    response_option_properties["spoken_text"] = string_schema();

    Array response_option_required;
    response_option_required.emplace_back("id");
    response_option_required.emplace_back("label");
    response_option_required.emplace_back("spoken_text");

    Object response_option_schema;
    response_option_schema["type"] = "object";
    response_option_schema["properties"] = response_option_properties;
    response_option_schema["required"] = response_option_required;

    Object skill_properties;
    skill_properties["name"] = string_schema();
    skill_properties["category"] = enum_schema({"attack", "buff", "debuff", "utility", "special"});
    skill_properties["targeting"] = enum_schema({"single", "multi", "self", "all_enemies", "all_allies"});
    skill_properties["power_tier"] = enum_schema({"none", "very_low", "low", "medium", "high", "very_high"});
    skill_properties["effect_type"] = enum_schema({"none", "bleed", "poison", "burn", "slow", "weaken_attack", "weaken_defense", "guard_break", "mark", "shield", "heal", "reposition", "stun", "summon"});
    skill_properties["cooldown_tier"] = enum_schema({"immediate", "short", "medium", "long", "very_long"});
    skill_properties["trigger_condition"] = string_schema();
    skill_properties["flavor_summary"] = string_schema();

    Array skill_required;
    skill_required.emplace_back("name");
    skill_required.emplace_back("category");
    skill_required.emplace_back("targeting");
    skill_required.emplace_back("power_tier");
    skill_required.emplace_back("effect_type");
    skill_required.emplace_back("cooldown_tier");
    skill_required.emplace_back("trigger_condition");
    skill_required.emplace_back("flavor_summary");

    Object skill_schema;
    skill_schema["type"] = "object";
    skill_schema["properties"] = skill_properties;
    skill_schema["required"] = skill_required;

    Object monster_properties;
    monster_properties["monster_name"] = string_schema();
    monster_properties["monster_type"] = enum_schema({"humanoid", "beast", "undead", "corrupted", "spirit"});
    monster_properties["role"] = enum_schema({"brute", "skirmisher", "caster", "controller", "support"});
    monster_properties["content_rarity"] = enum_schema({"common", "uncommon", "rare"});
    monster_properties["threat_level"] = enum_schema({"trash", "normal", "elite", "mini_boss", "boss"});
    monster_properties["flavor_description"] = string_schema();
    monster_properties["intro_line"] = string_schema();
    monster_properties["hp_tier"] = enum_schema({"very_low", "low", "medium", "high", "very_high"});
    monster_properties["attack_tier"] = enum_schema({"very_low", "low", "medium", "high", "very_high"});
    monster_properties["defense_tier"] = enum_schema({"very_low", "low", "medium", "high", "very_high"});
    monster_properties["speed_tier"] = enum_schema({"very_low", "low", "medium", "high", "very_high"});
    monster_properties["weakness_tags"] =
        enum_array_schema({"fire", "ice", "light", "dark", "steel", "bleed", "poison", "stagger"}, 0, 2);
    monster_properties["resistance_tags"] =
        enum_array_schema({"fire", "ice", "light", "dark", "steel", "bleed", "poison", "stagger"}, 0, 2);

    Object skills_schema;
    skills_schema["type"] = "array";
    skills_schema["minItems"] = 1;
    skills_schema["maxItems"] = 2;
    skills_schema["items"] = skill_schema;
    monster_properties["skills"] = skills_schema;

    Array monster_required;
    monster_required.emplace_back("monster_name");
    monster_required.emplace_back("monster_type");
    monster_required.emplace_back("role");
    monster_required.emplace_back("content_rarity");
    monster_required.emplace_back("threat_level");
    monster_required.emplace_back("flavor_description");
    monster_required.emplace_back("intro_line");
    monster_required.emplace_back("hp_tier");
    monster_required.emplace_back("attack_tier");
    monster_required.emplace_back("defense_tier");
    monster_required.emplace_back("speed_tier");
    monster_required.emplace_back("weakness_tags");
    monster_required.emplace_back("resistance_tags");
    monster_required.emplace_back("skills");

    Object monster_schema;
    monster_schema["type"] = "object";
    monster_schema["properties"] = monster_properties;
    monster_schema["required"] = monster_required;

    Object encounter_properties;
    encounter_properties["present"] = boolean_schema();
    encounter_properties["battle_hook"] = string_schema();
    encounter_properties["encounter_summary"] = string_schema();
    encounter_properties["encounter_tags"] =
        enum_array_schema({"solo", "group", "boss", "ambush", "pursuit", "ritual"}, 0, 2);
    encounter_properties["terrain_tags"] =
        enum_array_schema({"ruins", "fog", "forest", "road", "corridor", "shrine"}, 0, 2);
    encounter_properties["monster"] = monster_schema;

    Array encounter_required;
    encounter_required.emplace_back("present");
    encounter_required.emplace_back("battle_hook");
    encounter_required.emplace_back("encounter_summary");
    encounter_required.emplace_back("encounter_tags");
    encounter_required.emplace_back("terrain_tags");
    encounter_required.emplace_back("monster");

    Object encounter_schema;
    encounter_schema["type"] = "object";
    encounter_schema["properties"] = encounter_properties;
    encounter_schema["required"] = encounter_required;

    Object effect_properties;
    effect_properties["application"] = enum_schema({"instant", "temporary", "persistent", "progression"});
    effect_properties["stat"] = enum_schema({"hp", "attack", "defense", "accuracy", "mana", "progress", "none"});
    effect_properties["delta"] = integer_schema();
    effect_properties["duration_turns"] = integer_schema();
    effect_properties["summary"] = string_schema();

    Array effect_required;
    effect_required.emplace_back("application");
    effect_required.emplace_back("stat");
    effect_required.emplace_back("delta");
    effect_required.emplace_back("duration_turns");
    effect_required.emplace_back("summary");

    Object effect_schema;
    effect_schema["type"] = "object";
    effect_schema["properties"] = effect_properties;
    effect_schema["required"] = effect_required;

    Object item_properties;
    item_properties["name"] = string_schema();
    item_properties["type"] = enum_schema({"weapon", "armor", "consumable", "key"});
    item_properties["rarity"] = enum_schema({"common", "uncommon", "rare"});
    item_properties["effect"] = effect_schema;

    Array item_required;
    item_required.emplace_back("name");
    item_required.emplace_back("type");
    item_required.emplace_back("rarity");
    item_required.emplace_back("effect");

    Object item_schema;
    item_schema["type"] = "object";
    item_schema["properties"] = item_properties;
    item_schema["required"] = item_required;

    Object items_schema;
    items_schema["type"] = "array";
    items_schema["minItems"] = 1;
    items_schema["maxItems"] = 2;
    items_schema["items"] = item_schema;

    Object event_properties;
    event_properties["title"] = string_schema();
    event_properties["category"] = enum_schema({"combat", "non_combat"});
    event_properties["subtype"] = enum_schema({"monster", "discovery", "npc", "trap", "rest", "treasure"});
    event_properties["description"] = string_schema();

    Array event_required;
    event_required.emplace_back("title");
    event_required.emplace_back("category");
    event_required.emplace_back("subtype");
    event_required.emplace_back("description");

    Object event_schema;
    event_schema["type"] = "object";
    event_schema["properties"] = event_properties;
    event_schema["required"] = event_required;

    Object root_properties;
    root_properties["event"] = event_schema;
    root_properties["items"] = items_schema;
    root_properties["encounter"] = encounter_schema;
    Object scene_lines_schema;
    scene_lines_schema["type"] = "array";
    scene_lines_schema["minItems"] = 1;
    scene_lines_schema["maxItems"] = 3;
    scene_lines_schema["items"] = scene_line_schema;
    root_properties["scene_lines"] = scene_lines_schema;
    Object conversation_lines_schema;
    conversation_lines_schema["type"] = "array";
    conversation_lines_schema["minItems"] = 0;
    conversation_lines_schema["maxItems"] = 3;
    conversation_lines_schema["items"] = conversation_line_schema;
    root_properties["conversation_lines"] = conversation_lines_schema;
    Object response_options_schema;
    response_options_schema["type"] = "array";
    response_options_schema["minItems"] = 0;
    response_options_schema["maxItems"] = 3;
    response_options_schema["items"] = response_option_schema;
    root_properties["response_options"] = response_options_schema;

    Array root_required;
    root_required.emplace_back("event");
    root_required.emplace_back("items");
    root_required.emplace_back("encounter");
    root_required.emplace_back("scene_lines");
    root_required.emplace_back("conversation_lines");
    root_required.emplace_back("response_options");

    Object root_schema;
    root_schema["type"] = "object";
    root_schema["properties"] = root_properties;
    root_schema["required"] = root_required;
    return root_schema;
}

const simple_json::Value::Object& require_object(const simple_json::Value& value, const char* context) {
    if (!value.is_object()) {
        throw std::runtime_error(std::string(context) + " must be an object");
    }
    return value.as_object();
}

const simple_json::Value::Array& require_array(const simple_json::Value& value, const char* context) {
    if (!value.is_array()) {
        throw std::runtime_error(std::string(context) + " must be an array");
    }
    return value.as_array();
}

std::string require_string_field(const simple_json::Value::Object& object,
                                 const std::string& key,
                                 const char* context) {
    const auto it = object.find(key);
    if (it == object.end() || !it->second.is_string()) {
        throw std::runtime_error(std::string(context) + "." + key + " must be a string");
    }
    return it->second.as_string();
}

int require_int_field(const simple_json::Value::Object& object,
                      const std::string& key,
                      const char* context) {
    const auto it = object.find(key);
    if (it == object.end() || !it->second.is_number()) {
        throw std::runtime_error(std::string(context) + "." + key + " must be an integer");
    }
    return static_cast<int>(it->second.as_number());
}

bool require_bool_field(const simple_json::Value::Object& object,
                        const std::string& key,
                        const char* context) {
    const auto it = object.find(key);
    if (it == object.end() || !it->second.is_bool()) {
        throw std::runtime_error(std::string(context) + "." + key + " must be a boolean");
    }
    return it->second.as_bool();
}

void require_enum_value(const std::string& field_name,
                        const std::string& value,
                        const std::set<std::string>& allowed_values) {
    if (allowed_values.find(value) == allowed_values.end()) {
        throw std::runtime_error("Invalid enum value for " + field_name + ": " + value);
    }
}

std::vector<std::string> parse_string_tags(const simple_json::Value& value, const char* context) {
    const simple_json::Value::Array& array = require_array(value, context);
    std::vector<std::string> tags;
    for (const simple_json::Value& item : array) {
        if (!item.is_string()) {
            throw std::runtime_error(std::string(context) + " must contain only strings");
        }
        tags.push_back(normalize_tag_token(item.as_string()));
    }
    return tags;
}

void require_all_enum_values(const std::string& field_name,
                             const std::vector<std::string>& values,
                             const std::set<std::string>& allowed_values) {
    for (const std::string& value : values) {
        require_enum_value(field_name, value, allowed_values);
    }
}

std::set<std::string> build_allowed_event_speakers(const std::optional<EncounterDefinition>& encounter) {
    std::set<std::string> speakers {"서술자", "방랑자", "안개의 사냥단", "붉은 인장의 집행관"};
    if (encounter.has_value() && !encounter->primary_monster.monster_name.empty()) {
        speakers.insert(encounter->primary_monster.monster_name);
    }
    return speakers;
}

std::string stat_label(const std::string& stat) {
    if (stat == "hp") {
        return "체력";
    }
    if (stat == "attack") {
        return "공격력";
    }
    if (stat == "defense") {
        return "방어력";
    }
    if (stat == "accuracy") {
        return "명중";
    }
    if (stat == "mana") {
        return "마나";
    }
    if (stat == "progress") {
        return "진행";
    }
    return "직접 수치";
}

std::string build_effect_summary(const EffectData& effect) {
    if (effect.stat == "none") {
        return "특수한 상황 효과를 부여합니다";
    }
    if (effect.application == "instant") {
        if (effect.delta >= 0) {
            return stat_label(effect.stat) + "을 즉시 " + std::to_string(effect.delta) + " 회복합니다";
        }
        return stat_label(effect.stat) + "을 즉시 " + std::to_string(-effect.delta) + " 잃게 합니다";
    }
    if (effect.application == "temporary") {
        return stat_label(effect.stat) + "이 " + std::to_string(effect.duration_turns) +
               "턴 동안 " + std::to_string(effect.delta) + " 변합니다";
    }
    if (effect.application == "persistent") {
        return stat_label(effect.stat) + "이 지속적으로 " + std::to_string(effect.delta) + " 변합니다";
    }
    return "이 아이템은 진행 상태에 영향을 줍니다";
}

}  // namespace

EventGenerator::EventGenerator(LLMBackend& llm,
                               const KnowledgeGraph& graph,
                               const StoryState& story_state,
                               const ContextBuilder& context_builder,
                               AppConfig config)
    : llm_(llm),
      graph_(graph),
      story_state_(story_state),
      context_builder_(context_builder),
      config_(std::move(config)) {}

GeneratedEvent EventGenerator::generate(int turn,
                                        int roll,
                                        const std::string& player_id,
                                        const std::string& location_id) const {
    const bool checkpoint = is_checkpoint_turn(config_, turn);
    const std::string story_text = story_state_.build_prompt_context(900);
    const std::string enemy_variety_text = story_state_.build_enemy_variety_guide(360);
    const std::string context_text = context_builder_.build(graph_, location_id, player_id, config_);

    std::string previous_response;
    std::string previous_error;

    for (int attempt = 1; attempt <= config_.generation.max_retries; ++attempt) {
        const std::string prompt =
            build_prompt(turn, roll, checkpoint, story_text + '\n' + enemy_variety_text, context_text, previous_response, previous_error);
        app_logging::debug("Event generation attempt " + std::to_string(attempt) +
                           " for turn " + std::to_string(turn) +
                           " (checkpoint=" + std::string(checkpoint ? "true" : "false") + ")");
        app_logging::debug_block("event.prompt", prompt);
        const std::string raw_response =
            llm_.generate(prompt, build_event_format_schema(), config_.llm.structured_temperature);
        try {
            GeneratedEvent parsed = parse_response(raw_response, checkpoint, turn, roll);
            app_logging::debug_block("event.raw_response", raw_response);
            app_logging::info("Event generation succeeded on attempt " + std::to_string(attempt) +
                              " for turn " + std::to_string(turn) +
                              " with title '" + parsed.event.title + "'");
            return parsed;
        } catch (const std::exception& error) {
            previous_response = raw_response;
            previous_error = error.what();
            app_logging::warn("Event generation parse failed on attempt " + std::to_string(attempt) +
                              " for turn " + std::to_string(turn) + ": " + previous_error);
            app_logging::debug_block("event.failed_raw_response", previous_response);
            if (attempt == config_.generation.max_retries) {
                throw std::runtime_error("JSON event generation failed after " +
                                         std::to_string(config_.generation.max_retries) +
                                         " attempts: " + previous_error +
                                         "\nRaw response:\n" + previous_response);
            }
        }
    }

    throw std::runtime_error("Event generation loop exited unexpectedly");
}

std::string EventGenerator::build_prompt(int turn,
                                         int roll,
                                         bool checkpoint,
                                         const std::string& story_text,
                                         const std::string& context_text,
                                         const std::string& previous_response,
                                         const std::string& previous_error) const {
    std::ostringstream prompt;
    prompt << "당신은 TRPG 전투 콘텐츠 디자이너이자 사건 작가입니다.\n"
           << "반드시 유효한 JSON 객체 하나만 출력하세요. 마크다운, 코드블록, 설명문은 금지입니다.\n"
           << "허용된 최상위 키는 event, items, encounter, scene_lines, conversation_lines, response_options 뿐입니다. 다른 키를 추가하지 마세요.\n"
           << "중요: 전투 적의 절대 수치 HP, 공격력, 방어력, 속도, 데미지를 직접 만들지 마세요.\n"
           << "적은 반드시 tier 기반 정보만 생성하세요: hp_tier, attack_tier, defense_tier, speed_tier.\n"
           << "스킬도 절대 수치 대신 category, targeting, power_tier, effect_type, cooldown_tier 중심으로 생성하세요.\n"
           << "텍스트 필드(title, description, item.name, item.effect.summary, battle_hook, encounter_summary, monster_name, flavor_description, intro_line, skill.name, skill.flavor_summary)는 자연스러운 한국어로 작성하세요.\n"
           << "enum 필드는 정확한 영문 값만 사용하세요.\n"
           << "monster_type은 humanoid, beast, undead, corrupted, spirit 중 하나만 사용하세요.\n"
           << "encounter_tags는 solo, group, boss, ambush, pursuit, ritual 중에서 최대 2개만 사용하세요.\n"
           << "terrain_tags는 ruins, fog, forest, road, corridor, shrine 중에서 최대 2개만 사용하세요.\n"
           << "weakness_tags와 resistance_tags는 fire, ice, light, dark, steel, bleed, poison, stagger 중에서 최대 2개만 사용하세요.\n"
           << "허용 화자는 서술자, 방랑자, 안개의 사냥단, 붉은 인장의 집행관, 그리고 현재 적의 이름뿐입니다. system 같은 화자는 금지합니다.\n"
           << "scene_lines는 1~3개만 생성하세요. scene_lines의 line_type은 narration, action, thought만 사용하세요.\n"
           << "conversation_lines는 0~3개만 생성하세요. conversation_lines의 line_type은 dialogue, action, thought만 사용하세요.\n"
           << "response_options는 0~3개만 생성하세요. conversation_lines가 있으면 2~3개를 만들고, 없으면 빈 배열로 두세요.\n"
           << "response_options의 spoken_text는 방랑자가 실제로 말할 수 있는 한국어 한 문장이어야 합니다.\n"
           << "다음 단어들은 시스템 전용 언어이므로 텍스트 필드에서 절대 사용 금지입니다: "
           << joined_reserved_terms() << "\n"
           << "아이템은 1~2개를 생성하세요.\n"
           << "전투 이벤트(category=combat 또는 subtype=monster)면 encounter.present=true로 두고 encounter.monster.skills를 1~2개 채우세요.\n"
           << "비전투 이벤트면 encounter.present=false로 두고 encounter_tags, terrain_tags, weakness_tags, resistance_tags, skills는 빈 배열로 두세요.\n"
           << "비전투 이벤트에서도 encounter.monster 객체의 문자열 필드는 빈 문자열로 두고 tier 값은 medium으로 고정하세요.\n"
           << "item.effect.application에는 none을 쓰지 마세요. consumable은 instant, weapon/armor는 persistent, key는 progression을 우선 사용하세요.\n"
           << "description은 3~5문장 분량의 한국어 장면 서사여야 하고, 직접 대사가 필요하면 「 와 」를 사용하세요.\n"
           << "scene_lines와 conversation_lines는 description을 반복 복붙하지 말고, 실제 화면에 한 줄씩 출력할 수 있는 장면 진행으로 작성하세요.\n"
           << "체크포인트면 장기 서사의 전환점처럼 느껴지게 작성하세요.\n\n"
           << "현재 턴 정보:\n"
           << "turn=" << turn << '\n'
           << "d20_roll=" << roll << '\n'
           << "is_checkpoint=" << (checkpoint ? "true" : "false") << '\n'
           << story_text << '\n'
           << story_state_.build_dialogue_guide(120) << '\n'
           << context_text;

    if (!previous_error.empty()) {
        (void)previous_response;
        prompt << "\n\n직전 응답은 버리고 처음부터 다시 생성하세요.\n"
               << "이전 오류: " << previous_error << '\n'
               << "특히 JSON을 중간에 끊지 말고, 허용된 키 외의 새 필드를 만들지 마세요.";
    }

    return prompt.str();
}

GeneratedEvent EventGenerator::parse_response(const std::string& raw_response,
                                              bool checkpoint,
                                              int turn,
                                              int roll) const {
    const simple_json::Value root_value = simple_json::parse(raw_response);
    const simple_json::Value::Object& root = require_object(root_value, "root");
    const simple_json::Value::Object& event_object = require_object(root.at("event"), "event");

    EventData event;
    event.title = require_string_field(event_object, "title", "event");
    event.category = normalize_category(require_string_field(event_object, "category", "event"));
    event.subtype = normalize_subtype(require_string_field(event_object, "subtype", "event"));
    event.description = require_string_field(event_object, "description", "event");
    event.is_checkpoint = checkpoint;
    event.turn = turn;
    event.roll = roll;

    require_enum_value("event.category", event.category, valid_categories());
    require_enum_value("event.subtype", event.subtype, valid_subtypes());
    validate_no_reserved_terms("event.title", event.title);
    validate_no_reserved_terms("event.description", event.description);

    const simple_json::Value::Array& item_values = require_array(root.at("items"), "items");
    if (item_values.size() < static_cast<std::size_t>(config_.generation.item_min) ||
        item_values.size() > static_cast<std::size_t>(config_.generation.item_max)) {
        throw std::runtime_error("JSON output must contain between " +
                                 std::to_string(config_.generation.item_min) + " and " +
                                 std::to_string(config_.generation.item_max) + " items");
    }

    std::vector<ItemData> items;
    items.reserve(item_values.size());
    for (const simple_json::Value& item_value : item_values) {
        const simple_json::Value::Object& item_object = require_object(item_value, "item");
        const simple_json::Value::Object& effect_object = require_object(item_object.at("effect"), "item.effect");

        ItemData item;
        item.name = require_string_field(item_object, "name", "item");
        item.type = normalize_item_type(require_string_field(item_object, "type", "item"));
        item.rarity = normalize_rarity(require_string_field(item_object, "rarity", "item"));
        item.effect.stat = normalize_stat(require_string_field(effect_object, "stat", "item.effect"));
        item.effect.delta = require_int_field(effect_object, "delta", "item.effect");
        item.effect.duration_turns = require_int_field(effect_object, "duration_turns", "item.effect");
        item.effect.application = normalize_application(require_string_field(effect_object, "application", "item.effect"),
                                                        item.type,
                                                        item.effect.stat,
                                                        item.effect.delta);
        item.effect.summary = require_string_field(effect_object, "summary", "item.effect");

        require_enum_value("item.type", item.type, valid_item_types());
        require_enum_value("item.rarity", item.rarity, valid_rarities());
        require_enum_value("item.effect.application", item.effect.application, valid_effect_applications());
        require_enum_value("item.effect.stat", item.effect.stat, valid_effect_stats());
        if (item.effect.summary.empty()) {
            item.effect.summary = build_effect_summary(item.effect);
        }
        validate_no_reserved_terms("item.name", item.name);
        validate_no_reserved_terms("item.effect.summary", item.effect.summary);
        items.push_back(std::move(item));
    }

    std::optional<EncounterDefinition> encounter;
    const simple_json::Value::Object& encounter_object = require_object(root.at("encounter"), "encounter");
    const bool encounter_present = require_bool_field(encounter_object, "present", "encounter");
    if (encounter_present) {
        EncounterDefinition parsed_encounter;
        parsed_encounter.encounter_id = "encounter_turn_" + std::to_string(turn);
        parsed_encounter.turn = turn;
        parsed_encounter.is_checkpoint = checkpoint;
        parsed_encounter.battle_hook = require_string_field(encounter_object, "battle_hook", "encounter");
        parsed_encounter.encounter_summary =
            require_string_field(encounter_object, "encounter_summary", "encounter");
        parsed_encounter.encounter_tags = parse_string_tags(encounter_object.at("encounter_tags"), "encounter.encounter_tags");
        parsed_encounter.terrain_tags = parse_string_tags(encounter_object.at("terrain_tags"), "encounter.terrain_tags");

        const simple_json::Value::Object& monster_object = require_object(encounter_object.at("monster"), "encounter.monster");
        MonsterDefinition monster;
        monster.id = "monster_turn_" + std::to_string(turn);
        monster.monster_name = require_string_field(monster_object, "monster_name", "encounter.monster");
        monster.monster_type = require_string_field(monster_object, "monster_type", "encounter.monster");
        monster.role = normalize_monster_role(require_string_field(monster_object, "role", "encounter.monster"));
        monster.content_rarity =
            normalize_content_rarity(require_string_field(monster_object, "content_rarity", "encounter.monster"));
        monster.threat_level =
            normalize_threat_level(require_string_field(monster_object, "threat_level", "encounter.monster"));
        monster.flavor_description =
            require_string_field(monster_object, "flavor_description", "encounter.monster");
        monster.intro_line = require_string_field(monster_object, "intro_line", "encounter.monster");
        monster.hp_tier = normalize_stat_tier(require_string_field(monster_object, "hp_tier", "encounter.monster"));
        monster.attack_tier =
            normalize_stat_tier(require_string_field(monster_object, "attack_tier", "encounter.monster"));
        monster.defense_tier =
            normalize_stat_tier(require_string_field(monster_object, "defense_tier", "encounter.monster"));
        monster.speed_tier =
            normalize_stat_tier(require_string_field(monster_object, "speed_tier", "encounter.monster"));
        monster.weakness_tags = parse_string_tags(monster_object.at("weakness_tags"), "encounter.monster.weakness_tags");
        monster.resistance_tags = parse_string_tags(monster_object.at("resistance_tags"), "encounter.monster.resistance_tags");

        require_enum_value("monster.monster_type", monster.monster_type, valid_monster_types());
        require_all_enum_values("encounter.encounter_tags", parsed_encounter.encounter_tags, valid_encounter_tags());
        require_all_enum_values("encounter.terrain_tags", parsed_encounter.terrain_tags, valid_terrain_tags());
        require_all_enum_values("monster.weakness_tags", monster.weakness_tags, valid_affinity_tags());
        require_all_enum_values("monster.resistance_tags", monster.resistance_tags, valid_affinity_tags());
        validate_no_reserved_terms("encounter.battle_hook", parsed_encounter.battle_hook);
        validate_no_reserved_terms("encounter.encounter_summary", parsed_encounter.encounter_summary);
        validate_no_reserved_terms("monster.monster_name", monster.monster_name);
        validate_no_reserved_terms("monster.flavor_description", monster.flavor_description);
        validate_no_reserved_terms("monster.intro_line", monster.intro_line);

        const simple_json::Value::Array& skill_values = require_array(monster_object.at("skills"), "encounter.monster.skills");
        for (std::size_t index = 0; index < skill_values.size(); ++index) {
            const simple_json::Value::Object& skill_object = require_object(skill_values[index], "skill");
            SkillDefinition skill;
            skill.id = monster.id + "_skill_" + std::to_string(index + 1);
            skill.name = require_string_field(skill_object, "name", "skill");
            skill.category = normalize_skill_category(require_string_field(skill_object, "category", "skill"));
            skill.targeting = normalize_skill_targeting(require_string_field(skill_object, "targeting", "skill"));
            skill.power_tier = normalize_power_tier(require_string_field(skill_object, "power_tier", "skill"));
            skill.effect_type = normalize_skill_effect_type(require_string_field(skill_object, "effect_type", "skill"));
            skill.cooldown_tier = normalize_cooldown_tier(require_string_field(skill_object, "cooldown_tier", "skill"));
            skill.trigger_condition = normalize_tag_token(require_string_field(skill_object, "trigger_condition", "skill"));
            skill.flavor_summary = require_string_field(skill_object, "flavor_summary", "skill");
            validate_no_reserved_terms("skill.name", skill.name);
            validate_no_reserved_terms("skill.flavor_summary", skill.flavor_summary);
            monster.skills.push_back(std::move(skill));
        }

        parsed_encounter.primary_monster = std::move(monster);
        CombatDefinitionValidationResult validated =
            combat_definition_validator_.validate_and_repair(std::move(parsed_encounter));
        for (const std::string& repair : validated.repairs) {
            app_logging::warn("Combat definition repair: " + repair);
        }
        encounter = std::move(validated.encounter);
    }

    GeneratedEvent generated_event;
    generated_event.event = std::move(event);
    generated_event.items = std::move(items);
    generated_event.encounter = std::move(encounter);

    const std::set<std::string> allowed_speakers = build_allowed_event_speakers(encounter);

    const simple_json::Value::Array& scene_line_values = require_array(root.at("scene_lines"), "scene_lines");
    for (const simple_json::Value& line_value : scene_line_values) {
        const simple_json::Value::Object& line_object = require_object(line_value, "scene_line");
        SceneLine line;
        line.speaker = require_string_field(line_object, "speaker", "scene_line");
        line.line_type = require_string_field(line_object, "line_type", "scene_line");
        line.text = require_string_field(line_object, "text", "scene_line");
        require_enum_value("scene_line.line_type", line.line_type, valid_scene_only_line_types());
        if (allowed_speakers.find(line.speaker) == allowed_speakers.end()) {
            throw std::runtime_error("scene_line.speaker is not allowed: " + line.speaker);
        }
        validate_no_reserved_terms("scene_line.speaker", line.speaker);
        validate_no_reserved_terms("scene_line.text", line.text);
        generated_event.scene_lines.push_back(std::move(line));
    }

    const simple_json::Value::Array& conversation_line_values =
        require_array(root.at("conversation_lines"), "conversation_lines");
    for (const simple_json::Value& line_value : conversation_line_values) {
        const simple_json::Value::Object& line_object = require_object(line_value, "conversation_line");
        SceneLine line;
        line.speaker = require_string_field(line_object, "speaker", "conversation_line");
        line.line_type = require_string_field(line_object, "line_type", "conversation_line");
        line.text = require_string_field(line_object, "text", "conversation_line");
        require_enum_value("conversation_line.line_type", line.line_type, valid_conversation_line_types());
        if (allowed_speakers.find(line.speaker) == allowed_speakers.end()) {
            throw std::runtime_error("conversation_line.speaker is not allowed: " + line.speaker);
        }
        validate_no_reserved_terms("conversation_line.speaker", line.speaker);
        validate_no_reserved_terms("conversation_line.text", line.text);
        generated_event.conversation_lines.push_back(std::move(line));
    }

    const simple_json::Value::Array& response_option_values =
        require_array(root.at("response_options"), "response_options");
    for (const simple_json::Value& option_value : response_option_values) {
        const simple_json::Value::Object& option_object = require_object(option_value, "response_option");
        ResponseOption option;
        option.id = require_string_field(option_object, "id", "response_option");
        option.label = require_string_field(option_object, "label", "response_option");
        option.spoken_text = require_string_field(option_object, "spoken_text", "response_option");
        validate_no_reserved_terms("response_option.label", option.label);
        validate_no_reserved_terms("response_option.spoken_text", option.spoken_text);
        generated_event.response_options.push_back(std::move(option));
    }

    if (generated_event.conversation_lines.empty()) {
        generated_event.response_options.clear();
    }

    SemanticValidationResult validation = semantic_validator_.validate_and_repair(std::move(generated_event));
    for (const std::string& repair : validation.repairs) {
        app_logging::warn("Event semantic repair: " + repair);
    }
    return validation.event;
}
