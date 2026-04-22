#include "model_serialization.hpp"

#include <stdexcept>

namespace {

int read_int_field(const simple_json::Value::Object& object, const std::string& key) {
    return static_cast<int>(object.at(key).as_number());
}

double read_double_field(const simple_json::Value::Object& object, const std::string& key) {
    return object.at(key).as_number();
}

simple_json::Value string_array_to_dict(const std::vector<std::string>& values) {
    simple_json::Value::Array array;
    for (const std::string& value : values) {
        array.emplace_back(value);
    }
    return array;
}

std::vector<std::string> string_array_from_dict(const simple_json::Value& value) {
    if (!value.is_array()) {
        throw std::runtime_error("Expected string array");
    }
    std::vector<std::string> values;
    for (const simple_json::Value& item : value.as_array()) {
        values.push_back(item.as_string());
    }
    return values;
}

}  // namespace

simple_json::Value effect_data_to_dict(const EffectData& effect) {
    simple_json::Value::Object object;
    object["application"] = effect.application;
    object["stat"] = effect.stat;
    object["delta"] = effect.delta;
    object["duration_turns"] = effect.duration_turns;
    object["summary"] = effect.summary;
    return object;
}

EffectData effect_data_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("EffectData must be an object");
    }

    const auto& object = value.as_object();
    EffectData effect;
    effect.application = object.at("application").as_string();
    effect.stat = object.at("stat").as_string();
    effect.delta = read_int_field(object, "delta");
    effect.duration_turns = read_int_field(object, "duration_turns");
    effect.summary = object.at("summary").as_string();
    return effect;
}

simple_json::Value item_data_to_dict(const ItemData& item) {
    simple_json::Value::Object object;
    object["name"] = item.name;
    object["type"] = item.type;
    object["rarity"] = item.rarity;
    object["effect"] = effect_data_to_dict(item.effect);
    return object;
}

ItemData item_data_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("ItemData must be an object");
    }

    const auto& object = value.as_object();
    ItemData item;
    item.name = object.at("name").as_string();
    item.type = object.at("type").as_string();
    item.rarity = object.at("rarity").as_string();
    item.effect = effect_data_from_dict(object.at("effect"));
    return item;
}

simple_json::Value event_data_to_dict(const EventData& event) {
    simple_json::Value::Object object;
    object["title"] = event.title;
    object["description"] = event.description;
    object["category"] = event.category;
    object["subtype"] = event.subtype;
    object["is_checkpoint"] = event.is_checkpoint;
    object["turn"] = event.turn;
    object["roll"] = event.roll;
    return object;
}

EventData event_data_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("EventData must be an object");
    }

    const auto& object = value.as_object();
    EventData event;
    event.title = object.at("title").as_string();
    event.description = object.at("description").as_string();
    event.category = object.at("category").as_string();
    event.subtype = object.at("subtype").as_string();
    event.is_checkpoint = object.at("is_checkpoint").as_bool();
    event.turn = read_int_field(object, "turn");
    event.roll = read_int_field(object, "roll");
    return event;
}

simple_json::Value scene_line_to_dict(const SceneLine& line) {
    simple_json::Value::Object object;
    object["speaker"] = line.speaker;
    object["line_type"] = line.line_type;
    object["text"] = line.text;
    return object;
}

SceneLine scene_line_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("SceneLine must be an object");
    }

    const auto& object = value.as_object();
    SceneLine line;
    line.speaker = object.at("speaker").as_string();
    line.line_type = object.at("line_type").as_string();
    line.text = object.at("text").as_string();
    return line;
}

simple_json::Value response_option_to_dict(const ResponseOption& option) {
    simple_json::Value::Object object;
    object["id"] = option.id;
    object["label"] = option.label;
    object["spoken_text"] = option.spoken_text;
    return object;
}

ResponseOption response_option_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("ResponseOption must be an object");
    }

    const auto& object = value.as_object();
    ResponseOption option;
    option.id = object.at("id").as_string();
    option.label = object.at("label").as_string();
    option.spoken_text = object.at("spoken_text").as_string();
    return option;
}

simple_json::Value skill_definition_to_dict(const SkillDefinition& skill) {
    simple_json::Value::Object object;
    object["id"] = skill.id;
    object["name"] = skill.name;
    object["category"] = skill.category;
    object["targeting"] = skill.targeting;
    object["power_tier"] = skill.power_tier;
    object["effect_type"] = skill.effect_type;
    object["cooldown_tier"] = skill.cooldown_tier;
    object["trigger_condition"] = skill.trigger_condition;
    object["flavor_summary"] = skill.flavor_summary;
    return object;
}

SkillDefinition skill_definition_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("SkillDefinition must be an object");
    }

    const auto& object = value.as_object();
    SkillDefinition skill;
    skill.id = object.at("id").as_string();
    skill.name = object.at("name").as_string();
    skill.category = object.at("category").as_string();
    skill.targeting = object.at("targeting").as_string();
    skill.power_tier = object.at("power_tier").as_string();
    skill.effect_type = object.at("effect_type").as_string();
    skill.cooldown_tier = object.at("cooldown_tier").as_string();
    skill.trigger_condition = object.at("trigger_condition").as_string();
    skill.flavor_summary = object.at("flavor_summary").as_string();
    return skill;
}

simple_json::Value monster_definition_to_dict(const MonsterDefinition& monster) {
    simple_json::Value::Object object;
    object["id"] = monster.id;
    object["monster_name"] = monster.monster_name;
    object["monster_type"] = monster.monster_type;
    object["role"] = monster.role;
    object["content_rarity"] = monster.content_rarity;
    object["threat_level"] = monster.threat_level;
    object["flavor_description"] = monster.flavor_description;
    object["intro_line"] = monster.intro_line;
    object["hp_tier"] = monster.hp_tier;
    object["attack_tier"] = monster.attack_tier;
    object["defense_tier"] = monster.defense_tier;
    object["speed_tier"] = monster.speed_tier;
    object["weakness_tags"] = string_array_to_dict(monster.weakness_tags);
    object["resistance_tags"] = string_array_to_dict(monster.resistance_tags);

    simple_json::Value::Array skills;
    for (const SkillDefinition& skill : monster.skills) {
        skills.emplace_back(skill_definition_to_dict(skill));
    }
    object["skills"] = skills;
    return object;
}

MonsterDefinition monster_definition_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("MonsterDefinition must be an object");
    }

    const auto& object = value.as_object();
    MonsterDefinition monster;
    monster.id = object.at("id").as_string();
    monster.monster_name = object.at("monster_name").as_string();
    monster.monster_type = object.at("monster_type").as_string();
    monster.role = object.at("role").as_string();
    monster.content_rarity = object.at("content_rarity").as_string();
    monster.threat_level = object.at("threat_level").as_string();
    monster.flavor_description = object.at("flavor_description").as_string();
    monster.intro_line = object.at("intro_line").as_string();
    monster.hp_tier = object.at("hp_tier").as_string();
    monster.attack_tier = object.at("attack_tier").as_string();
    monster.defense_tier = object.at("defense_tier").as_string();
    monster.speed_tier = object.at("speed_tier").as_string();
    monster.weakness_tags = string_array_from_dict(object.at("weakness_tags"));
    monster.resistance_tags = string_array_from_dict(object.at("resistance_tags"));
    for (const simple_json::Value& skill_value : object.at("skills").as_array()) {
        monster.skills.push_back(skill_definition_from_dict(skill_value));
    }
    return monster;
}

simple_json::Value encounter_definition_to_dict(const EncounterDefinition& encounter) {
    simple_json::Value::Object object;
    object["encounter_id"] = encounter.encounter_id;
    object["turn"] = encounter.turn;
    object["is_checkpoint"] = encounter.is_checkpoint;
    object["battle_hook"] = encounter.battle_hook;
    object["encounter_summary"] = encounter.encounter_summary;
    object["encounter_tags"] = string_array_to_dict(encounter.encounter_tags);
    object["terrain_tags"] = string_array_to_dict(encounter.terrain_tags);
    object["primary_monster"] = monster_definition_to_dict(encounter.primary_monster);
    return object;
}

EncounterDefinition encounter_definition_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("EncounterDefinition must be an object");
    }

    const auto& object = value.as_object();
    EncounterDefinition encounter;
    encounter.encounter_id = object.at("encounter_id").as_string();
    encounter.turn = read_int_field(object, "turn");
    encounter.is_checkpoint = object.at("is_checkpoint").as_bool();
    encounter.battle_hook = object.at("battle_hook").as_string();
    encounter.encounter_summary = object.at("encounter_summary").as_string();
    encounter.encounter_tags = string_array_from_dict(object.at("encounter_tags"));
    encounter.terrain_tags = string_array_from_dict(object.at("terrain_tags"));
    encounter.primary_monster = monster_definition_from_dict(object.at("primary_monster"));
    return encounter;
}

simple_json::Value combat_balance_profile_to_dict(const CombatBalanceProfile& profile) {
    simple_json::Value::Object object;
    object["act_index"] = profile.act_index;
    object["player_level"] = profile.player_level;
    object["hp_scalar"] = profile.hp_scalar;
    object["damage_scalar"] = profile.damage_scalar;
    object["defense_scalar"] = profile.defense_scalar;
    object["speed_scalar"] = profile.speed_scalar;
    return object;
}

CombatBalanceProfile combat_balance_profile_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("CombatBalanceProfile must be an object");
    }

    const auto& object = value.as_object();
    CombatBalanceProfile profile;
    profile.act_index = read_int_field(object, "act_index");
    profile.player_level = read_int_field(object, "player_level");
    profile.hp_scalar = read_double_field(object, "hp_scalar");
    profile.damage_scalar = read_double_field(object, "damage_scalar");
    profile.defense_scalar = read_double_field(object, "defense_scalar");
    profile.speed_scalar = read_double_field(object, "speed_scalar");
    return profile;
}

simple_json::Value resolved_stat_block_to_dict(const ResolvedStatBlock& stats) {
    simple_json::Value::Object object;
    object["max_hp"] = stats.max_hp;
    object["attack"] = stats.attack;
    object["defense"] = stats.defense;
    object["speed"] = stats.speed;
    object["accuracy"] = stats.accuracy;
    return object;
}

ResolvedStatBlock resolved_stat_block_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("ResolvedStatBlock must be an object");
    }

    const auto& object = value.as_object();
    ResolvedStatBlock stats;
    stats.max_hp = read_int_field(object, "max_hp");
    stats.attack = read_int_field(object, "attack");
    stats.defense = read_int_field(object, "defense");
    stats.speed = read_int_field(object, "speed");
    stats.accuracy = read_int_field(object, "accuracy");
    return stats;
}

simple_json::Value resolved_skill_spec_to_dict(const ResolvedSkillSpec& spec) {
    simple_json::Value::Object object;
    object["definition"] = skill_definition_to_dict(spec.definition);
    object["power_value"] = spec.power_value;
    object["cooldown_rounds"] = spec.cooldown_rounds;
    return object;
}

ResolvedSkillSpec resolved_skill_spec_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("ResolvedSkillSpec must be an object");
    }

    const auto& object = value.as_object();
    ResolvedSkillSpec spec;
    spec.definition = skill_definition_from_dict(object.at("definition"));
    spec.power_value = read_int_field(object, "power_value");
    spec.cooldown_rounds = read_int_field(object, "cooldown_rounds");
    return spec;
}

simple_json::Value runtime_combat_setup_to_dict(const RuntimeCombatSetup& setup) {
    simple_json::Value::Object object;
    object["encounter"] = encounter_definition_to_dict(setup.encounter);
    object["balance_profile"] = combat_balance_profile_to_dict(setup.balance_profile);
    object["enemy_stats"] = resolved_stat_block_to_dict(setup.enemy_stats);

    simple_json::Value::Array skills;
    for (const ResolvedSkillSpec& skill : setup.enemy_skills) {
        skills.emplace_back(resolved_skill_spec_to_dict(skill));
    }
    object["enemy_skills"] = skills;
    return object;
}

RuntimeCombatSetup runtime_combat_setup_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("RuntimeCombatSetup must be an object");
    }

    const auto& object = value.as_object();
    RuntimeCombatSetup setup;
    setup.encounter = encounter_definition_from_dict(object.at("encounter"));
    setup.balance_profile = combat_balance_profile_from_dict(object.at("balance_profile"));
    setup.enemy_stats = resolved_stat_block_from_dict(object.at("enemy_stats"));
    for (const simple_json::Value& skill_value : object.at("enemy_skills").as_array()) {
        setup.enemy_skills.push_back(resolved_skill_spec_from_dict(skill_value));
    }
    return setup;
}

simple_json::Value generated_event_to_dict(const GeneratedEvent& event) {
    simple_json::Value::Object object;
    object["event"] = event_data_to_dict(event.event);

    simple_json::Value::Array items;
    for (const ItemData& item : event.items) {
        items.emplace_back(item_data_to_dict(item));
    }
    object["items"] = items;

    if (event.encounter.has_value()) {
        object["encounter"] = encounter_definition_to_dict(*event.encounter);
    } else {
        object["encounter"] = simple_json::Value();
    }

    simple_json::Value::Array scene_lines;
    for (const SceneLine& line : event.scene_lines) {
        scene_lines.emplace_back(scene_line_to_dict(line));
    }
    object["scene_lines"] = scene_lines;

    simple_json::Value::Array conversation_lines;
    for (const SceneLine& line : event.conversation_lines) {
        conversation_lines.emplace_back(scene_line_to_dict(line));
    }
    object["conversation_lines"] = conversation_lines;

    simple_json::Value::Array response_options;
    for (const ResponseOption& option : event.response_options) {
        response_options.emplace_back(response_option_to_dict(option));
    }
    object["response_options"] = response_options;
    object["selected_response_id"] = event.selected_response_id;
    object["selected_response_text"] = event.selected_response_text;
    return object;
}

GeneratedEvent generated_event_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("GeneratedEvent must be an object");
    }

    const auto& object = value.as_object();
    GeneratedEvent event;
    event.event = event_data_from_dict(object.at("event"));
    for (const simple_json::Value& item_value : object.at("items").as_array()) {
        event.items.push_back(item_data_from_dict(item_value));
    }
    if (object.contains("encounter") && !object.at("encounter").is_null()) {
        event.encounter = encounter_definition_from_dict(object.at("encounter"));
    }
    if (object.contains("scene_lines")) {
        for (const simple_json::Value& line_value : object.at("scene_lines").as_array()) {
            event.scene_lines.push_back(scene_line_from_dict(line_value));
        }
    }
    if (object.contains("conversation_lines")) {
        for (const simple_json::Value& line_value : object.at("conversation_lines").as_array()) {
            event.conversation_lines.push_back(scene_line_from_dict(line_value));
        }
    }
    if (object.contains("response_options")) {
        for (const simple_json::Value& option_value : object.at("response_options").as_array()) {
            event.response_options.push_back(response_option_from_dict(option_value));
        }
    }
    if (object.contains("selected_response_id")) {
        event.selected_response_id = object.at("selected_response_id").as_string();
    }
    if (object.contains("selected_response_text")) {
        event.selected_response_text = object.at("selected_response_text").as_string();
    }
    return event;
}
