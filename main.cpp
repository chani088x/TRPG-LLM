#include "combat_state.hpp"
#include "config.hpp"
#include "context_builder.hpp"
#include "event_applier.hpp"
#include "event_generator.hpp"
#include "game_state.hpp"
#include "knowledge_graph.hpp"
#include "llamacpp_backend.hpp"
#include "logging.hpp"
#include "narrative_generator.hpp"
#include "ollama_backend.hpp"
#include "save_repository.hpp"
#include "story_state.hpp"
#include "turn_log_writer.hpp"

#include <clocale>
#include <cctype>
#include <iostream>
#include <memory>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

#ifdef _WIN32
void configure_console_utf8() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    std::setlocale(LC_ALL, ".65001");
}
#else
void configure_console_utf8() {}
#endif

std::string category_label(const std::string& category) {
    if (category == "combat") {
        return "전투";
    }
    if (category == "non_combat") {
        return "비전투";
    }
    return category;
}

std::string subtype_label(const std::string& subtype) {
    if (subtype == "monster") {
        return "몬스터";
    }
    if (subtype == "discovery") {
        return "발견";
    }
    if (subtype == "npc") {
        return "NPC";
    }
    if (subtype == "trap") {
        return "함정";
    }
    if (subtype == "rest") {
        return "휴식";
    }
    if (subtype == "treasure") {
        return "보물";
    }
    return subtype;
}

std::string monster_role_label(const std::string& role) {
    if (role == "brute") {
        return "돌격형";
    }
    if (role == "skirmisher") {
        return "기동형";
    }
    if (role == "caster") {
        return "주술형";
    }
    if (role == "controller") {
        return "제압형";
    }
    return role;
}

std::string threat_level_label(const std::string& threat_level) {
    if (threat_level == "trash") {
        return "잡몹";
    }
    if (threat_level == "normal") {
        return "일반";
    }
    if (threat_level == "elite") {
        return "정예";
    }
    if (threat_level == "mini_boss") {
        return "준보스";
    }
    if (threat_level == "boss") {
        return "보스";
    }
    return threat_level;
}

std::string tier_label(const std::string& tier) {
    if (tier == "very_low") {
        return "매우 낮음";
    }
    if (tier == "low") {
        return "낮음";
    }
    if (tier == "medium") {
        return "중간";
    }
    if (tier == "high") {
        return "높음";
    }
    if (tier == "very_high") {
        return "매우 높음";
    }
    if (tier == "none") {
        return "없음";
    }
    if (tier == "immediate") {
        return "즉시";
    }
    if (tier == "short") {
        return "짧음";
    }
    if (tier == "long") {
        return "김";
    }
    if (tier == "very_long") {
        return "매우 김";
    }
    return tier;
}

std::string item_type_label(const std::string& item_type) {
    if (item_type == "weapon") {
        return "무기";
    }
    if (item_type == "armor") {
        return "방어구";
    }
    if (item_type == "consumable") {
        return "소모품";
    }
    if (item_type == "key") {
        return "핵심 아이템";
    }
    return item_type;
}

std::string rarity_label(const std::string& rarity) {
    if (rarity == "common") {
        return "일반";
    }
    if (rarity == "uncommon") {
        return "고급";
    }
    if (rarity == "rare") {
        return "희귀";
    }
    return rarity;
}

std::string effect_application_label(const std::string& application) {
    if (application == "instant") {
        return "즉시";
    }
    if (application == "temporary") {
        return "일시";
    }
    if (application == "persistent") {
        return "지속";
    }
    if (application == "progression") {
        return "진행";
    }
    return application;
}

std::string effect_stat_label(const std::string& stat) {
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
        return "스토리 진행";
    }
    if (stat == "none") {
        return "직접 수치 없음";
    }
    return stat;
}

std::string skill_kind_label(const std::string& kind) {
    if (kind == "attack") {
        return "공격";
    }
    if (kind == "buff") {
        return "강화";
    }
    if (kind == "debuff") {
        return "약화";
    }
    if (kind == "utility") {
        return "기교";
    }
    if (kind == "special") {
        return "특수";
    }
    return kind;
}

std::string skill_target_label(const std::string& target) {
    if (target == "self") {
        return "자신";
    }
    if (target == "single") {
        return "단일";
    }
    if (target == "multi") {
        return "다중";
    }
    if (target == "all_enemies") {
        return "모든 적";
    }
    if (target == "all_allies") {
        return "모든 아군";
    }
    return target;
}

std::string effect_type_label(const std::string& effect_type) {
    if (effect_type == "none") {
        return "직접 효과 없음";
    }
    if (effect_type == "bleed") {
        return "출혈";
    }
    if (effect_type == "poison") {
        return "중독";
    }
    if (effect_type == "burn") {
        return "화상";
    }
    if (effect_type == "slow") {
        return "둔화";
    }
    if (effect_type == "weaken_attack") {
        return "공격 약화";
    }
    if (effect_type == "weaken_defense") {
        return "방어 약화";
    }
    if (effect_type == "guard_break") {
        return "가드 붕괴";
    }
    if (effect_type == "mark") {
        return "표식";
    }
    if (effect_type == "shield") {
        return "보호막";
    }
    if (effect_type == "heal") {
        return "회복";
    }
    if (effect_type == "reposition") {
        return "재배치";
    }
    if (effect_type == "stun") {
        return "기절";
    }
    if (effect_type == "summon") {
        return "소환";
    }
    return effect_type;
}

void print_scene_lines(const std::vector<SceneLine>& lines,
                       const std::string& indent,
                       const std::string& title = "장면 라인") {
    if (lines.empty()) {
        return;
    }

    std::cout << indent << title << ":\n";
    for (const SceneLine& line : lines) {
        std::cout << indent << "  - ";
        if (line.line_type == "dialogue") {
            std::cout << line.speaker << ": " << line.text;
        } else if (line.line_type == "action") {
            std::cout << "[" << line.speaker << " 행동] " << line.text;
        } else if (line.line_type == "thought") {
            std::cout << "[" << line.speaker << " 생각] " << line.text;
        } else {
            std::cout << "[" << line.speaker << "] " << line.text;
        }
        std::cout << '\n';
    }
}

bool try_parse_choice_index(const std::string& raw_input, std::size_t option_count, std::size_t& index_out) {
    if (raw_input.empty()) {
        index_out = 0;
        return option_count > 0;
    }

    for (char ch : raw_input) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }

    const int parsed = std::stoi(raw_input);
    if (parsed < 1 || parsed > static_cast<int>(option_count)) {
        return false;
    }

    index_out = static_cast<std::size_t>(parsed - 1);
    return true;
}

bool is_blank_text(const std::string& text) {
    for (char ch : text) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

bool has_custom_response_option(const GeneratedEvent& generated_event) {
    for (const ResponseOption& option : generated_event.response_options) {
        if (option.id == "custom_freeform") {
            return true;
        }
    }
    return false;
}

void append_custom_response_option(GeneratedEvent& generated_event) {
    if (has_custom_response_option(generated_event)) {
        return;
    }

    generated_event.response_options.push_back(
        ResponseOption {"custom_freeform", "직접 입력한다.", "내 말로 직접 답한다."});
}

std::string read_custom_response_text() {
    while (true) {
        std::cout << "  직접 말할 내용을 입력하세요: ";
        std::string custom_text;
        if (!std::getline(std::cin, custom_text)) {
            std::cin.clear();
            return {};
        }
        if (!is_blank_text(custom_text)) {
            return custom_text;
        }
        std::cout << "  빈 응답은 사용할 수 없습니다.\n";
    }
}

void run_conversation_loop(GeneratedEvent& generated_event) {
    print_scene_lines(generated_event.conversation_lines, "  ", "대화 라인");
    if (generated_event.response_options.empty() && generated_event.conversation_lines.empty()) {
        return;
    }

    append_custom_response_option(generated_event);

    std::cout << "  응답 선택:\n";
    for (std::size_t index = 0; index < generated_event.response_options.size(); ++index) {
        const ResponseOption& option = generated_event.response_options[index];
        std::cout << "    " << (index + 1) << ". " << option.label << " - " << option.spoken_text << '\n';
    }

    std::size_t selected_index = 0;
    while (true) {
        std::cout << "  선택 번호 입력 (기본 1, 마지막 번호는 직접 입력): ";
        std::string raw_input;
        if (!std::getline(std::cin, raw_input)) {
            std::cin.clear();
            selected_index = 0;
            break;
        }
        if (try_parse_choice_index(raw_input, generated_event.response_options.size(), selected_index)) {
            break;
        }
        std::cout << "  올바른 번호를 입력해주세요.\n";
    }

    ResponseOption selected = generated_event.response_options[selected_index];
    if (selected.id == "custom_freeform") {
        const std::string custom_text = read_custom_response_text();
        if (!custom_text.empty()) {
            selected.spoken_text = custom_text;
            selected.label = "직접 입력";
        }
    }

    generated_event.selected_response_id = selected.id;
    generated_event.selected_response_text = selected.spoken_text;
    if (!selected.spoken_text.empty()) {
        generated_event.conversation_lines.push_back(SceneLine {"방랑자", "dialogue", selected.spoken_text});
        std::cout << "  선택한 응답 : " << selected.spoken_text << '\n';
    }
}

std::unique_ptr<LLMBackend> create_backend(const AppConfig& config) {
    if (config.llm.backend == "ollama") {
        return std::make_unique<OllamaBackend>(config);
    }
    if (config.llm.backend == "llamacpp") {
        return std::make_unique<LlamaCppBackend>();
    }
    throw std::runtime_error("Unsupported LLM backend: " + config.llm.backend);
}

std::string resolve_location_name(const KnowledgeGraph& graph, const std::string& location_id) {
    const auto node = graph.get_node(location_id);
    if (!node.has_value()) {
        return location_id;
    }
    const auto it = node->attributes.find("name");
    if (it == node->attributes.end() || it->second.empty()) {
        return location_id;
    }
    return it->second;
}

void print_generated_event(const GeneratedEvent& generated_event) {
    std::cout << generated_event.event.title << '\n';
    std::cout << "  분류     : " << category_label(generated_event.event.category) << '\n';
    std::cout << "  세부유형 : " << subtype_label(generated_event.event.subtype) << '\n';
    std::cout << "  설명     : " << generated_event.event.description << '\n';
    print_scene_lines(generated_event.scene_lines, "  ", "장면 라인");
    std::cout << "  아이템:\n";
    for (const ItemData& item : generated_event.items) {
        std::cout << "    - " << item.name
                  << " [" << item_type_label(item.type) << ", " << rarity_label(item.rarity) << "] "
                  << item.effect.summary
                  << " {적용=" << effect_application_label(item.effect.application)
                  << ", 대상=" << effect_stat_label(item.effect.stat)
                  << ", 수치=" << item.effect.delta
                  << ", 지속턴=" << item.effect.duration_turns
                  << "}\n";
    }

    if (generated_event.encounter.has_value()) {
        const EncounterDefinition& encounter = *generated_event.encounter;
        const MonsterDefinition& monster = encounter.primary_monster;
        std::cout << "  적 데이터:\n";
        std::cout << "    - 이름      : " << monster.monster_name << " (" << monster.monster_type << ")\n";
        std::cout << "    - 역할/위협 : " << monster_role_label(monster.role)
                  << " / " << threat_level_label(monster.threat_level) << '\n';
        std::cout << "    - 티어      : HP " << tier_label(monster.hp_tier)
                  << ", ATK " << tier_label(monster.attack_tier)
                  << ", DEF " << tier_label(monster.defense_tier)
                  << ", SPD " << tier_label(monster.speed_tier) << '\n';
        std::cout << "    - 조우태그   : ";
        for (std::size_t index = 0; index < encounter.encounter_tags.size(); ++index) {
            if (index > 0) {
                std::cout << ", ";
            }
            std::cout << encounter.encounter_tags[index];
        }
        std::cout << '\n';
        std::cout << "    - 등장 대사 : " << monster.intro_line << '\n';
        std::cout << "    - 스킬:\n";
        for (const SkillDefinition& skill : monster.skills) {
            std::cout << "      * " << skill.name
                      << " [" << skill_kind_label(skill.category) << ", " << skill_target_label(skill.targeting) << "] "
                      << skill.flavor_summary
                      << " {위력티어=" << tier_label(skill.power_tier)
                      << ", 효과=" << effect_type_label(skill.effect_type)
                      << ", 쿨다운티어=" << tier_label(skill.cooldown_tier)
                      << ", 발동조건=" << (skill.trigger_condition.empty() ? "none" : skill.trigger_condition)
                      << "}\n";
        }
    }
}

void print_narrative_segment(const std::string& section_name, const NarrativeSegment& segment) {
    std::cout << "\n=== " << section_name << " ===\n";
    std::cout << segment.heading << '\n';
    std::cout << segment.body << '\n';
    print_scene_lines(segment.lines, "", "장면 라인");
}

void print_combat_preview(const PlayerCombatState& player_state, const RuntimeCombatSetup& encounter) {
    std::cout << "  전투 프리뷰:\n";
    std::cout << "    - 플레이어 : " << player_state.name
              << " (HP " << player_state.current_hp << "/" << player_state.max_hp
              << ", ATK " << player_state.attack
              << ", DEF " << player_state.defense
              << ", ACC " << player_state.accuracy
              << ", MANA " << player_state.mana
              << ", SPD " << player_state.speed
              << ")\n";
    std::cout << "    - 조우 대상 : " << encounter.encounter.primary_monster.monster_name
              << " / 위협도 " << threat_level_label(encounter.encounter.primary_monster.threat_level) << '\n';
    std::cout << "    - 환산 스탯 : HP " << encounter.enemy_stats.max_hp
              << ", ATK " << encounter.enemy_stats.attack
              << ", DEF " << encounter.enemy_stats.defense
              << ", ACC " << encounter.enemy_stats.accuracy
              << ", SPD " << encounter.enemy_stats.speed << '\n';
}

}  // namespace

int main() {
    try {
        configure_console_utf8();
        app_logging::initialize();
        const AppConfig config = load_config();
        app_logging::info("Application started. Log file: " + app_logging::log_path());
        std::unique_ptr<LLMBackend> backend = create_backend(config);
        std::random_device random_device;
        const unsigned int rng_seed = random_device();
        GameState game_state = GameState::create_default(rng_seed);
        ContextBuilder context_builder;
        NarrativeGenerator narrative_generator(*backend, game_state.story_state, config);
        EventGenerator generator(*backend,
                                 game_state.graph,
                                 game_state.story_state,
                                 context_builder,
                                 config);
        EventApplier event_applier;
        SaveRepository save_repository;
        TurnLogWriter turn_log_writer;
        turn_log_writer.start_new_session(game_state);
        save_repository.save(game_state, "autosave");

        std::mt19937 engine(game_state.session.rng_seed);
        std::uniform_int_distribution<int> dice(1, config.game.dice_sides);

        print_narrative_segment("프롤로그",
                                narrative_generator.generate_prologue(game_state.player.name,
                                                                     resolve_location_name(game_state.graph,
                                                                                           game_state.current_location_id)));

        for (int turn = 1; turn <= game_state.session.max_turns; ++turn) {
            const int roll = dice(engine);
            const bool checkpoint = is_checkpoint_turn(config, turn);

            std::cout << "\n=== 턴 " << turn << " ===\n";
            std::cout << "현재 Act : " << game_state.story_state.current_act() << "/"
                      << game_state.story_state.total_acts()
                      << " - " << game_state.story_state.act_title() << '\n';
            std::cout << "Act 목표 : " << game_state.story_state.act_goal() << '\n';
            std::cout << "열린 떡밥 : " << game_state.story_state.open_thread_count()
                      << " / 해결된 떡밥 : " << game_state.story_state.resolved_thread_count() << '\n';
            std::cout << "활성 목표 : " << game_state.quest_state.active_objective_count()
                      << " / 완료 목표 : " << game_state.quest_state.completed_objective_count() << '\n';
            std::cout << "현재 목표 : " << game_state.quest_state.primary_objective_title() << '\n';
            if (checkpoint) {
                std::cout << "[체크포인트]\n";
            }
            std::cout << "d20 굴림: " << roll << '\n';

            GeneratedEvent generated_event =
                generator.generate(turn, roll, game_state.player.id, game_state.current_location_id);
            print_generated_event(generated_event);
            run_conversation_loop(generated_event);
            const AppliedEventResult applied_result = event_applier.apply(game_state, generated_event);

            if (applied_result.encounter.has_value()) {
                const PlayerCombatState player_state = build_player_combat_state(game_state.player);
                print_combat_preview(player_state, *applied_result.encounter);
            }

            if (!applied_result.quest_update_summary.empty()) {
                std::cout << "  목표 갱신  : " << applied_result.quest_update_summary << '\n';
            }

            turn_log_writer.append_turn(game_state, applied_result);
            save_repository.save(game_state, "autosave");

            if (checkpoint) {
                print_narrative_segment("체크포인트 서사",
                                        narrative_generator.generate_checkpoint_story(generated_event,
                                                                                      game_state.event_history));
            }

            if (checkpoint && turn < game_state.session.max_turns) {
                print_narrative_segment("장 전환",
                                        narrative_generator.generate_act_transition(generated_event));
            }
        }

        print_narrative_segment("에필로그", narrative_generator.generate_epilogue(game_state.event_history));
        std::cout << "\n12개 이벤트를 모두 통과해 보스전 조건이 충족되었습니다.\n";
        std::cout << "최종 KG 노드 수: " << game_state.graph.node_count() << '\n';
        std::cout << "최종 KG 엣지 수: " << game_state.graph.edge_count() << '\n';
        game_state.session.game_completed = true;
        save_repository.save(game_state, "autosave");
        app_logging::info("Application completed successfully.");
        app_logging::shutdown();
        return 0;
    } catch (const std::exception& error) {
        app_logging::error("Fatal error: " + std::string(error.what()));
        app_logging::shutdown();
        std::cerr << "치명적 오류: " << error.what() << '\n';
        return 1;
    }
}
