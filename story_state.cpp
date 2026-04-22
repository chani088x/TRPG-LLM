#include "story_state.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace {

std::string truncate_text(const std::string& text, std::size_t limit) {
    if (text.size() <= limit) {
        return text;
    }
    if (limit <= 3) {
        return text.substr(0, limit);
    }
    return text.substr(0, limit - 3) + "...";
}

simple_json::Value story_beat_to_json(const StoryBeat& beat) {
    simple_json::Value::Object object;
    object["turn"] = beat.turn;
    object["checkpoint"] = beat.checkpoint;
    object["location_name"] = beat.location_name;
    object["title"] = beat.title;
    object["summary"] = beat.summary;
    object["category"] = beat.category;
    object["subtype"] = beat.subtype;
    return object;
}

simple_json::Value story_thread_to_json(const StoryThread& thread) {
    simple_json::Value::Object object;
    object["id"] = thread.id;
    object["description"] = thread.description;
    object["status"] = thread.status;
    object["introduced_turn"] = thread.introduced_turn;
    object["resolved_turn"] = thread.resolved_turn;
    return object;
}

simple_json::Value enemy_memory_to_json(const EnemyMemory& enemy) {
    simple_json::Value::Object object;
    object["turn"] = enemy.turn;
    object["monster_name"] = enemy.monster_name;
    object["monster_type"] = enemy.monster_type;
    object["role"] = enemy.role;
    object["threat_level"] = enemy.threat_level;
    return object;
}

StoryBeat story_beat_from_json(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("StoryBeat must be an object");
    }
    const auto& object = value.as_object();

    StoryBeat beat;
    beat.turn = static_cast<int>(object.at("turn").as_number());
    beat.checkpoint = object.at("checkpoint").as_bool();
    beat.location_name = object.at("location_name").as_string();
    beat.title = object.at("title").as_string();
    beat.summary = object.at("summary").as_string();
    beat.category = object.at("category").as_string();
    beat.subtype = object.at("subtype").as_string();
    return beat;
}

StoryThread story_thread_from_json(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("StoryThread must be an object");
    }
    const auto& object = value.as_object();

    StoryThread thread;
    thread.id = object.at("id").as_string();
    thread.description = object.at("description").as_string();
    thread.status = object.at("status").as_string();
    thread.introduced_turn = static_cast<int>(object.at("introduced_turn").as_number());
    thread.resolved_turn = static_cast<int>(object.at("resolved_turn").as_number());
    return thread;
}

EnemyMemory enemy_memory_from_json(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("EnemyMemory must be an object");
    }
    const auto& object = value.as_object();

    EnemyMemory enemy;
    enemy.turn = static_cast<int>(object.at("turn").as_number());
    enemy.monster_name = object.at("monster_name").as_string();
    enemy.monster_type = object.at("monster_type").as_string();
    enemy.role = object.at("role").as_string();
    enemy.threat_level = object.at("threat_level").as_string();
    return enemy;
}

}  // namespace

StoryState StoryState::create_default() {
    StoryState state;
    state.world_premise_ =
        "중세 판타지 세계의 변두리인 망각의 갈림길 일대에서, 안개와 폐허 속에 잠든 재앙이 서서히 깨어나고 있다.";
    state.player_role_ = "방랑자는 살아남기 위해 폐허를 돌파하면서도 이 지역을 뒤덮은 불길한 징조의 근원을 찾아야 한다.";
    state.main_goal_ = "네 번의 전환점을 거쳐 재앙의 배후를 찾아내고, 마지막에는 보스전으로 이어질 결전을 준비한다.";
    state.looming_threat_ = "정체를 알 수 없는 포식자와 폐허에 잠든 어둠이 길목마다 방랑자를 압박한다.";
    state.story_tone_ = "불길하고 음습하지만, 단서를 모을수록 진실이 또렷해지는 다크 판타지 미스터리";
    state.enemy_faction_ = "안개의 사냥단";
    state.enemy_leader_ = "붉은 인장의 집행관";
    state.cursed_relic_ = "붉은 심장 인장";
    state.final_destination_ = "흑요 성문";
    state.story_motif_ = "붉은 안개, 은빛 흔적, 피로 새겨진 문양";
    state.refresh_act_frame();
    state.open_thread("망각의 갈림길에서 처음 감지된 재앙의 근원을 찾아야 한다.", 0);
    state.open_thread(state.enemy_faction_ + "이 폐허와 안개숲에서 무엇을 노리는지 밝혀야 한다.", 0);
    state.open_thread(state.cursed_relic_ + "의 정체와 힘의 근원을 파악해야 한다.", 0);
    state.refresh_story_question();
    return state;
}

void StoryState::register_event(const GeneratedEvent& generated_event, const std::string& location_name) {
    StoryBeat beat;
    beat.turn = generated_event.event.turn;
    beat.checkpoint = generated_event.event.is_checkpoint;
    beat.location_name = location_name;
    beat.title = generated_event.event.title;
    beat.summary = truncate_text(generated_event.event.description, 160);
    beat.category = generated_event.event.category;
    beat.subtype = generated_event.event.subtype;
    recent_beats_.push_back(std::move(beat));
    trim_recent_history();

    if (generated_event.event.category == "combat") {
        looming_threat_ = generated_event.event.title + " 같은 적대 세력이 방랑자의 여정을 가로막고 있다.";
        if (generated_event.encounter.has_value()) {
            const MonsterDefinition& monster = generated_event.encounter->primary_monster;
            recent_enemies_.push_back(EnemyMemory {
                generated_event.event.turn,
                monster.monster_name,
                monster.monster_type,
                monster.role,
                monster.threat_level
            });
            trim_enemy_history();
        }
    } else if (generated_event.event.subtype == "discovery" || generated_event.event.subtype == "npc") {
        open_thread(generated_event.event.title + "에서 발견한 단서가 아직 완전히 해명되지 않았다.",
                    generated_event.event.turn);
    }

    for (const ItemData& item : generated_event.items) {
        if (item.type == "key" || item.effect.application == "progression" || item.effect.stat == "progress") {
            resolve_oldest_open_thread(generated_event.event.turn);
            open_thread(item.name + "의 의미와 쓰임새를 밝혀야 한다.", generated_event.event.turn);
        }
    }

    if (generated_event.event.is_checkpoint) {
        recent_checkpoint_title_ = generated_event.event.title;
        record_act_recap();
        resolve_oldest_open_thread(generated_event.event.turn);
        open_thread("체크포인트 사건 '" + generated_event.event.title + "'의 여파가 다음 장면에 이어져야 한다.",
                    generated_event.event.turn);
        if (completed_checkpoints_ < total_acts_) {
            ++completed_checkpoints_;
        }
        if (current_act_ < total_acts_) {
            ++current_act_;
            refresh_act_frame();
        }
    }

    refresh_story_question();
}

std::string StoryState::build_prompt_context(std::size_t char_budget) const {
    std::ostringstream out;
    out << "스토리 상태:\n";
    out << "- 세계 전제: " << world_premise_ << '\n';
    out << "- 플레이어 역할: " << player_role_ << '\n';
    out << "- 장기 목표: " << main_goal_ << '\n';
    out << "- 서사 톤: " << story_tone_ << '\n';
    out << "- 적대 세력: " << enemy_faction_ << '\n';
    out << "- 적대자 핵심 인물: " << enemy_leader_ << '\n';
    out << "- 핵심 유물: " << cursed_relic_ << '\n';
    out << "- 최종 목적지: " << final_destination_ << '\n';
    out << "- 반복 모티프: " << story_motif_ << '\n';
    out << "- 현재 Act: " << current_act_ << "/" << total_acts_ << " - " << act_title_ << '\n';
    out << "- 현재 Act 목표: " << act_goal_ << '\n';
    out << "- 현재 압박: " << act_pressure_ << '\n';
    out << "- 임박한 위협: " << looming_threat_ << '\n';
    out << "- 현재 핵심 질문: " << current_story_question_ << '\n';
    if (!recent_checkpoint_title_.empty()) {
        out << "- 최근 체크포인트: " << recent_checkpoint_title_ << '\n';
    }

    std::size_t current_length = out.str().size();

    const auto append_thread_section = [&](const std::string& header_text, const std::string& status) {
        std::size_t local_length = current_length;
        bool wrote_header = false;
        for (const StoryThread& thread : threads_) {
            if (thread.status != status) {
                continue;
            }
            if (!wrote_header) {
                const std::string header = header_text;
                if (local_length + header.size() > char_budget) {
                    break;
                }
                out << header;
                local_length += header.size();
                wrote_header = true;
            }
            const std::string line =
                "  * [" + thread.id + "] " + thread.description +
                (status == "resolved" ? " (해결 턴 " + std::to_string(thread.resolved_turn) + ")" : "") +
                '\n';
            if (local_length + line.size() > char_budget) {
                break;
            }
            out << line;
            local_length += line.size();
        }
        return local_length;
    };

    current_length = append_thread_section("- 열린 떡밥:\n", "open");
    current_length = append_thread_section("- 최근 해결된 떡밥:\n", "resolved");

    if (!completed_act_recaps_.empty()) {
        const std::string header = "- 이전 장 요약:\n";
        if (current_length + header.size() <= char_budget) {
            out << header;
            current_length += header.size();
        }
        for (auto it = completed_act_recaps_.rbegin(); it != completed_act_recaps_.rend(); ++it) {
            const std::string line = "  * " + *it + '\n';
            if (current_length + line.size() > char_budget) {
                break;
            }
            out << line;
            current_length += line.size();
        }
    }

    if (!recent_beats_.empty()) {
        const std::string header = "- 최근 사건:\n";
        if (current_length + header.size() <= char_budget) {
            out << header;
            current_length += header.size();
        }
        for (auto it = recent_beats_.rbegin(); it != recent_beats_.rend(); ++it) {
            const std::string line =
                "  * 턴 " + std::to_string(it->turn) +
                (it->checkpoint ? " [체크포인트]" : "") +
                " / " + it->location_name + " / " + it->title + ": " + it->summary + '\n';
            if (current_length + line.size() > char_budget) {
                break;
            }
            out << line;
            current_length += line.size();
        }
    }

    return out.str();
}

std::string StoryState::build_dialogue_guide(std::size_t char_budget) const {
    std::ostringstream out;
    out << "대사 지침:\n";
    out << "- 방랑자: 짧고 거친 문장으로 말하며, 두려움을 숨기고 버티려는 의지가 느껴져야 한다.\n";
    out << "- " << enemy_faction_
        << ": 사냥감에게 판결을 내리듯 차갑고 위협적으로 말한다.\n";
    out << "- " << enemy_leader_
        << ": 이미 모든 흐름을 알고 있다는 듯 낮고 확신에 찬 어조로 말한다.\n";
    out << "- 조력자, 잔향, 메아리: 은유적이고 불완전한 문장으로 경고나 단서를 남긴다.\n";
    out << "- 대사는 한두 문장으로 짧게 두고, 장면의 긴장을 찌르듯 배치한다.\n";
    return truncate_text(out.str(), char_budget);
}

std::string StoryState::build_enemy_variety_guide(std::size_t char_budget) const {
    std::ostringstream out;
    out << "적 다양성 지침:\n";
    switch (current_act_) {
        case 1:
            out << "- 현재 장 후보 풀: 길목 추격자(humanoid/skirmisher), 오염 늑대(beast/skirmisher), 폐허 망자(undead/brute), 안개 정찰 주술사(corrupted/caster), 길목 잔향(spirit/controller)\n";
            break;
        case 2:
            out << "- 현재 장 후보 풀: 숲 사냥꾼(humanoid/skirmisher), 썩은 수목 짐승(beast/brute), 안개 망령(spirit/controller), 피문양 사제(corrupted/caster), 무너진 병사(undead/brute)\n";
            break;
        case 3:
            out << "- 현재 장 후보 풀: 의식 집행병(humanoid/controller), 인장 수호수(beast/brute), 타락한 서기관(corrupted/caster), 무덤 기사(undead/brute), 성문 잔영(spirit/support)\n";
            break;
        default:
            out << "- 현재 장 후보 풀: 흑요 성문 수문장(humanoid/brute), 인장 집행관(corrupted/controller), 의식 망령(spirit/caster), 피에 잠식된 기사(undead/brute), 심장 짐승(beast/brute)\n";
            break;
    }
    out << "- 같은 monster_name을 연속해서 재사용하지 마세요.\n";
    out << "- 최근 2턴에 나온 monster_type과 role 조합은 우선 피하세요.\n";
    out << "- beast만 반복하지 말고 humanoid, undead, corrupted, spirit를 섞으세요.\n";

    if (!recent_enemies_.empty()) {
        out << "- 최근 등장 적:\n";
        std::size_t count = 0;
        for (auto it = recent_enemies_.rbegin(); it != recent_enemies_.rend() && count < 4; ++it, ++count) {
            out << "  * 턴 " << it->turn << ": "
                << it->monster_name << " (" << it->monster_type << ", " << it->role
                << ", " << it->threat_level << ")\n";
        }
    }
    return truncate_text(out.str(), char_budget);
}

simple_json::Value StoryState::to_dict() const {
    simple_json::Value::Object root;
    root["world_premise"] = world_premise_;
    root["player_role"] = player_role_;
    root["main_goal"] = main_goal_;
    root["looming_threat"] = looming_threat_;
    root["recent_checkpoint_title"] = recent_checkpoint_title_;
    root["story_tone"] = story_tone_;
    root["enemy_faction"] = enemy_faction_;
    root["enemy_leader"] = enemy_leader_;
    root["cursed_relic"] = cursed_relic_;
    root["final_destination"] = final_destination_;
    root["story_motif"] = story_motif_;
    root["current_story_question"] = current_story_question_;
    root["total_acts"] = total_acts_;
    root["current_act"] = current_act_;
    root["completed_checkpoints"] = completed_checkpoints_;
    root["act_title"] = act_title_;
    root["act_goal"] = act_goal_;
    root["act_pressure"] = act_pressure_;
    root["next_thread_id"] = next_thread_id_;

    simple_json::Value::Array threads;
    for (const StoryThread& thread : threads_) {
        threads.emplace_back(story_thread_to_json(thread));
    }
    root["threads"] = threads;

    simple_json::Value::Array beats;
    for (const StoryBeat& beat : recent_beats_) {
        beats.emplace_back(story_beat_to_json(beat));
    }
    root["recent_beats"] = beats;

    simple_json::Value::Array enemies;
    for (const EnemyMemory& enemy : recent_enemies_) {
        enemies.emplace_back(enemy_memory_to_json(enemy));
    }
    root["recent_enemies"] = enemies;

    simple_json::Value::Array recaps;
    for (const std::string& recap : completed_act_recaps_) {
        recaps.emplace_back(recap);
    }
    root["completed_act_recaps"] = recaps;
    return root;
}

StoryState StoryState::from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("StoryState::from_dict expected an object");
    }
    const auto& object = value.as_object();

    StoryState state;
    state.world_premise_ = object.at("world_premise").as_string();
    state.player_role_ = object.at("player_role").as_string();
    state.main_goal_ = object.at("main_goal").as_string();
    state.looming_threat_ = object.at("looming_threat").as_string();
    state.recent_checkpoint_title_ = object.at("recent_checkpoint_title").as_string();
    state.story_tone_ = object.contains("story_tone") ? object.at("story_tone").as_string() : "";
    state.enemy_faction_ = object.contains("enemy_faction") ? object.at("enemy_faction").as_string() : "";
    state.enemy_leader_ = object.contains("enemy_leader") ? object.at("enemy_leader").as_string() : "";
    state.cursed_relic_ = object.contains("cursed_relic") ? object.at("cursed_relic").as_string() : "";
    state.final_destination_ = object.contains("final_destination") ? object.at("final_destination").as_string() : "";
    state.story_motif_ = object.contains("story_motif") ? object.at("story_motif").as_string() : "";
    state.current_story_question_ =
        object.contains("current_story_question") ? object.at("current_story_question").as_string() : "";
    state.total_acts_ = static_cast<int>(object.at("total_acts").as_number());
    state.current_act_ = static_cast<int>(object.at("current_act").as_number());
    state.completed_checkpoints_ = static_cast<int>(object.at("completed_checkpoints").as_number());
    state.act_title_ = object.at("act_title").as_string();
    state.act_goal_ = object.at("act_goal").as_string();
    state.act_pressure_ = object.at("act_pressure").as_string();
    state.next_thread_id_ = static_cast<int>(object.at("next_thread_id").as_number());

    if (object.contains("threads")) {
        for (const simple_json::Value& thread : object.at("threads").as_array()) {
            state.threads_.push_back(story_thread_from_json(thread));
        }
    } else if (object.contains("unresolved_threads")) {
        for (const simple_json::Value& thread : object.at("unresolved_threads").as_array()) {
            state.open_thread(thread.as_string(), 0);
        }
    }
    for (const simple_json::Value& beat : object.at("recent_beats").as_array()) {
        state.recent_beats_.push_back(story_beat_from_json(beat));
    }
    if (object.contains("recent_enemies")) {
        for (const simple_json::Value& enemy : object.at("recent_enemies").as_array()) {
            state.recent_enemies_.push_back(enemy_memory_from_json(enemy));
        }
    }
    if (object.contains("completed_act_recaps")) {
        for (const simple_json::Value& recap : object.at("completed_act_recaps").as_array()) {
            state.completed_act_recaps_.push_back(recap.as_string());
        }
    }
    state.trim_recent_history();
    state.trim_thread_history();
    state.trim_enemy_history();
    if (state.current_story_question_.empty()) {
        state.refresh_story_question();
    }
    return state;
}

int StoryState::current_act() const {
    return current_act_;
}

int StoryState::total_acts() const {
    return total_acts_;
}

int StoryState::completed_checkpoints() const {
    return completed_checkpoints_;
}

const std::string& StoryState::act_title() const {
    return act_title_;
}

const std::string& StoryState::act_goal() const {
    return act_goal_;
}

int StoryState::open_thread_count() const {
    return static_cast<int>(std::count_if(threads_.begin(), threads_.end(), [](const StoryThread& thread) {
        return thread.status == "open";
    }));
}

int StoryState::resolved_thread_count() const {
    return static_cast<int>(std::count_if(threads_.begin(), threads_.end(), [](const StoryThread& thread) {
        return thread.status == "resolved";
    }));
}

void StoryState::refresh_act_frame() {
    switch (current_act_) {
        case 1:
            act_title_ = "불길한 길목";
            act_goal_ = "망각의 갈림길에서 살아남으며 재앙의 첫 단서를 확보한다.";
            act_pressure_ = "작은 습격과 불길한 발견이 이어지며, 배후 세력의 그림자가 서서히 모습을 드러낸다.";
            break;
        case 2:
            act_title_ = "안개 속 추적";
            act_goal_ = "폐허와 숲에 남은 흔적을 따라가며 적대 세력의 의도를 드러낸다.";
            act_pressure_ = "방랑자를 노리는 세력이 노골적으로 움직이기 시작하고, 이전 단서들이 하나로 모이기 시작한다.";
            break;
        case 3:
            act_title_ = "배후의 윤곽";
            act_goal_ = "체크포인트에서 드러난 진실을 바탕으로 배후 세력과 직접 충돌할 준비를 한다.";
            act_pressure_ = "이제 우연한 사건은 줄어들고, 적과 세계의 비밀이 직접적으로 방랑자를 압박한다.";
            break;
        default:
            act_title_ = "최후의 관문";
            act_goal_ = "모은 단서와 자원을 바탕으로 보스전 직전의 결전 서사를 완성한다.";
            act_pressure_ = "모든 떡밥이 한 지점으로 수렴하며, 마지막 싸움을 피할 수 없는 분위기가 짙어진다.";
            break;
    }
}

void StoryState::refresh_story_question() {
    for (const StoryThread& thread : threads_) {
        if (thread.status == "open") {
            current_story_question_ = thread.description;
            return;
        }
    }
    current_story_question_ = final_destination_ + "에서 기다리는 결전의 진실은 무엇인가?";
}

void StoryState::open_thread(const std::string& description, int introduced_turn) {
    if (description.empty()) {
        return;
    }
    for (StoryThread& thread : threads_) {
        if (thread.description != description) {
            continue;
        }
        if (thread.status == "open") {
            return;
        }
        thread.status = "open";
        thread.introduced_turn = introduced_turn;
        thread.resolved_turn = 0;
        refresh_story_question();
        return;
    }

    StoryThread thread;
    thread.id = "thread_" + std::to_string(next_thread_id_++);
    thread.description = description;
    thread.status = "open";
    thread.introduced_turn = introduced_turn;
    threads_.push_back(std::move(thread));
    trim_thread_history();
    refresh_story_question();
}

void StoryState::resolve_thread_by_id(const std::string& thread_id, int resolved_turn) {
    for (StoryThread& thread : threads_) {
        if (thread.id != thread_id || thread.status == "resolved") {
            continue;
        }
        thread.status = "resolved";
        thread.resolved_turn = resolved_turn;
        refresh_story_question();
        return;
    }
}

void StoryState::resolve_oldest_open_thread(int resolved_turn) {
    StoryThread* oldest_open = nullptr;
    for (StoryThread& thread : threads_) {
        if (thread.status != "open") {
            continue;
        }
        if (oldest_open == nullptr || thread.introduced_turn < oldest_open->introduced_turn) {
            oldest_open = &thread;
        }
    }
    if (oldest_open != nullptr) {
        oldest_open->status = "resolved";
        oldest_open->resolved_turn = resolved_turn;
    }
    refresh_story_question();
}

void StoryState::record_act_recap() {
    std::ostringstream recap;
    recap << "Act " << current_act_ << " 요약: ";
    if (!recent_checkpoint_title_.empty()) {
        recap << recent_checkpoint_title_ << " 이후 ";
    }
    if (!recent_beats_.empty()) {
        recap << recent_beats_.back().title << "까지 이어지며 ";
    }
    recap << "방랑자는 " << enemy_faction_ << "의 의도를 조금 더 파악했고, "
          << cursed_relic_ << "과 " << final_destination_ << "를 향한 단서가 선명해졌다.";
    completed_act_recaps_.push_back(recap.str());
    if (completed_act_recaps_.size() > 3) {
        completed_act_recaps_.erase(completed_act_recaps_.begin());
    }
}

void StoryState::trim_recent_history() {
    if (recent_beats_.size() > 5) {
        recent_beats_.erase(recent_beats_.begin(), recent_beats_.begin() + (recent_beats_.size() - 5));
    }
}

void StoryState::trim_thread_history() {
    const int max_open_threads = 6;
    const int max_resolved_threads = 4;

    while (open_thread_count() > max_open_threads) {
        auto it = std::find_if(threads_.begin(), threads_.end(), [](const StoryThread& thread) {
            return thread.status == "open";
        });
        if (it == threads_.end()) {
            break;
        }
        threads_.erase(it);
    }

    while (resolved_thread_count() > max_resolved_threads) {
        auto it = std::find_if(threads_.begin(), threads_.end(), [](const StoryThread& thread) {
            return thread.status == "resolved";
        });
        if (it == threads_.end()) {
            break;
        }
        threads_.erase(it);
    }
}

void StoryState::trim_enemy_history() {
    if (recent_enemies_.size() > 6) {
        recent_enemies_.erase(recent_enemies_.begin(),
                              recent_enemies_.begin() + (recent_enemies_.size() - 6));
    }
}
