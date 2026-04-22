#include "quest_state.hpp"

#include <algorithm>
#include <stdexcept>

namespace {

simple_json::Value objective_to_dict(const QuestObjective& objective) {
    simple_json::Value::Object object;
    object["id"] = objective.id;
    object["title"] = objective.title;
    object["description"] = objective.description;
    object["type"] = objective.type;
    object["status"] = objective.status;
    object["introduced_turn"] = objective.introduced_turn;
    object["resolved_turn"] = objective.resolved_turn;
    return object;
}

QuestObjective objective_from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("QuestObjective must be an object");
    }

    const auto& object = value.as_object();
    QuestObjective objective;
    objective.id = object.at("id").as_string();
    objective.title = object.at("title").as_string();
    objective.description = object.at("description").as_string();
    objective.type = object.at("type").as_string();
    objective.status = object.at("status").as_string();
    objective.introduced_turn = static_cast<int>(object.at("introduced_turn").as_number());
    objective.resolved_turn = static_cast<int>(object.at("resolved_turn").as_number());
    return objective;
}

std::string build_act_objective_title(const StoryState& story_state) {
    return "Act " + std::to_string(story_state.current_act()) + " 목표";
}

bool is_progress_item(const ItemData& item) {
    return item.type == "key" || item.effect.application == "progression" || item.effect.stat == "progress";
}

}  // namespace

simple_json::Value QuestUpdate::to_dict() const {
    simple_json::Value::Object object;
    simple_json::Value::Array opened;
    for (const std::string& id : opened_objective_ids) {
        opened.emplace_back(id);
    }
    object["opened_objective_ids"] = opened;

    simple_json::Value::Array completed;
    for (const std::string& id : completed_objective_ids) {
        completed.emplace_back(id);
    }
    object["completed_objective_ids"] = completed;
    object["primary_objective_id"] = primary_objective_id;
    object["summary"] = summary;
    return object;
}

QuestState QuestState::create_default(const StoryState& story_state) {
    QuestState state;
    state.tracked_act_ = story_state.current_act();
    state.main_objective_id_ = state.open_objective("붉은 심장 인장의 진실 추적",
                                                    "재앙의 배후를 찾아내고 흑요 성문으로 향할 준비를 갖춘다.",
                                                    "main",
                                                    0,
                                                    nullptr);
    state.current_act_objective_id_ =
        state.open_objective(build_act_objective_title(story_state),
                             story_state.act_goal(),
                             "act",
                             0,
                             nullptr);
    state.set_primary_objective(state.current_act_objective_id_, nullptr);
    state.refresh_main_objective(story_state);
    return state;
}

QuestUpdate QuestState::register_event(const GeneratedEvent& generated_event,
                                       const std::string& location_name,
                                       const StoryState& story_state) {
    QuestUpdate update;
    const int turn = generated_event.event.turn;

    if (generated_event.event.subtype == "discovery" ||
        generated_event.event.subtype == "npc" ||
        generated_event.event.subtype == "treasure") {
        open_objective(generated_event.event.title + " 조사",
                       location_name + "에서 벌어진 '" + generated_event.event.title +
                           "' 사건의 배후와 의미를 추적한다.",
                       "clue",
                       turn,
                       &update);
    }

    bool saw_progress_item = false;
    for (const ItemData& item : generated_event.items) {
        if (!is_progress_item(item)) {
            continue;
        }
        saw_progress_item = true;
        complete_oldest_active_of_type("clue", turn, &update);
        open_objective(item.name + "의 쓰임새 파악",
                       "획득한 핵심 아이템 '" + item.name + "'의 용도와 다음 사용처를 밝혀야 한다.",
                       "relic",
                       turn,
                       &update);
    }

    if (generated_event.event.is_checkpoint) {
        complete_oldest_active_of_type("clue", turn, &update);
        if (saw_progress_item) {
            complete_oldest_active_of_type("relic", turn, &update);
        }
    }

    sync_act_objective(story_state, turn, &update);
    refresh_main_objective(story_state);

    if (generated_event.event.is_checkpoint &&
        story_state.current_act() >= story_state.total_acts() &&
        story_state.completed_checkpoints() >= story_state.total_acts()) {
        finale_ready_ = true;
        open_objective("최후 결전 진입",
                       "모든 단서가 모였다. 흑요 성문으로 향해 보스전에 진입할 수 있다.",
                       "boss_gate",
                       turn,
                       &update);
    }

    if (primary_objective_id_.empty()) {
        if (!current_act_objective_id_.empty()) {
            set_primary_objective(current_act_objective_id_, &update);
        } else {
            set_primary_objective(main_objective_id_, &update);
        }
    }

    update.summary =
        "목표 갱신: 활성 " + std::to_string(active_objective_count()) +
        " / 완료 " + std::to_string(completed_objective_count()) +
        " / 현재 목표 '" + primary_objective_title() + "'";
    return update;
}

int QuestState::active_objective_count() const {
    return static_cast<int>(std::count_if(objectives_.begin(), objectives_.end(), [](const QuestObjective& objective) {
        return objective.status == "active";
    }));
}

int QuestState::completed_objective_count() const {
    return static_cast<int>(std::count_if(objectives_.begin(), objectives_.end(), [](const QuestObjective& objective) {
        return objective.status == "completed";
    }));
}

std::string QuestState::primary_objective_id() const {
    return primary_objective_id_;
}

std::string QuestState::primary_objective_title() const {
    for (const QuestObjective& objective : objectives_) {
        if (objective.id == primary_objective_id_ && objective.status == "active") {
            return objective.title;
        }
    }
    for (const QuestObjective& objective : objectives_) {
        if (objective.status == "active") {
            return objective.title;
        }
    }
    return "진행 중인 목표 없음";
}

std::string QuestState::primary_objective_description() const {
    for (const QuestObjective& objective : objectives_) {
        if (objective.id == primary_objective_id_ && objective.status == "active") {
            return objective.description;
        }
    }
    for (const QuestObjective& objective : objectives_) {
        if (objective.status == "active") {
            return objective.description;
        }
    }
    return "모든 활성 목표가 정리되었습니다.";
}

bool QuestState::finale_ready() const {
    return finale_ready_;
}

simple_json::Value QuestState::to_dict() const {
    simple_json::Value::Object root;
    root["next_objective_id"] = next_objective_id_;
    root["tracked_act"] = tracked_act_;
    root["finale_ready"] = finale_ready_;
    root["main_objective_id"] = main_objective_id_;
    root["current_act_objective_id"] = current_act_objective_id_;
    root["primary_objective_id"] = primary_objective_id_;

    simple_json::Value::Array objectives;
    for (const QuestObjective& objective : objectives_) {
        objectives.emplace_back(objective_to_dict(objective));
    }
    root["objectives"] = objectives;
    return root;
}

QuestState QuestState::from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("QuestState::from_dict expected an object");
    }

    const auto& object = value.as_object();
    QuestState state;
    state.next_objective_id_ = static_cast<int>(object.at("next_objective_id").as_number());
    state.tracked_act_ = static_cast<int>(object.at("tracked_act").as_number());
    state.finale_ready_ = object.at("finale_ready").as_bool();
    state.main_objective_id_ = object.at("main_objective_id").as_string();
    state.current_act_objective_id_ = object.at("current_act_objective_id").as_string();
    state.primary_objective_id_ = object.at("primary_objective_id").as_string();

    for (const simple_json::Value& objective_value : object.at("objectives").as_array()) {
        state.objectives_.push_back(objective_from_dict(objective_value));
    }
    state.trim_completed_history();
    return state;
}

std::string QuestState::open_objective(const std::string& title,
                                       const std::string& description,
                                       const std::string& type,
                                       int introduced_turn,
                                       QuestUpdate* update) {
    for (QuestObjective& objective : objectives_) {
        if (objective.title != title || objective.type != type) {
            continue;
        }
        if (objective.status == "active") {
            return objective.id;
        }
        objective.status = "active";
        objective.description = description;
        objective.introduced_turn = introduced_turn;
        objective.resolved_turn = 0;
        if (update != nullptr) {
            update->opened_objective_ids.push_back(objective.id);
        }
        return objective.id;
    }

    QuestObjective objective;
    objective.id = "objective_" + std::to_string(next_objective_id_++);
    objective.title = title;
    objective.description = description;
    objective.type = type;
    objective.status = "active";
    objective.introduced_turn = introduced_turn;
    objectives_.push_back(objective);
    if (update != nullptr) {
        update->opened_objective_ids.push_back(objective.id);
    }
    return objective.id;
}

bool QuestState::complete_objective_by_id(const std::string& id, int resolved_turn, QuestUpdate* update) {
    if (id.empty()) {
        return false;
    }

    for (QuestObjective& objective : objectives_) {
        if (objective.id != id || objective.status != "active") {
            continue;
        }
        objective.status = "completed";
        objective.resolved_turn = resolved_turn;
        if (update != nullptr) {
            update->completed_objective_ids.push_back(objective.id);
        }
        if (primary_objective_id_ == objective.id) {
            primary_objective_id_.clear();
        }
        trim_completed_history();
        return true;
    }
    return false;
}

bool QuestState::complete_oldest_active_of_type(const std::string& type, int resolved_turn, QuestUpdate* update) {
    QuestObjective* oldest = nullptr;
    for (QuestObjective& objective : objectives_) {
        if (objective.status != "active" || objective.type != type) {
            continue;
        }
        if (oldest == nullptr || objective.introduced_turn < oldest->introduced_turn) {
            oldest = &objective;
        }
    }
    return oldest != nullptr && complete_objective_by_id(oldest->id, resolved_turn, update);
}

void QuestState::set_primary_objective(const std::string& id, QuestUpdate* update) {
    primary_objective_id_ = id;
    if (update != nullptr) {
        update->primary_objective_id = id;
    }
}

void QuestState::sync_act_objective(const StoryState& story_state, int turn, QuestUpdate* update) {
    if (tracked_act_ != story_state.current_act()) {
        complete_objective_by_id(current_act_objective_id_, turn, update);
        tracked_act_ = story_state.current_act();
        current_act_objective_id_ =
            open_objective(build_act_objective_title(story_state),
                           story_state.act_goal(),
                           "act",
                           turn,
                           update);
        set_primary_objective(current_act_objective_id_, update);
        return;
    }

    if (current_act_objective_id_.empty()) {
        current_act_objective_id_ =
            open_objective(build_act_objective_title(story_state),
                           story_state.act_goal(),
                           "act",
                           turn,
                           update);
    }

    for (QuestObjective& objective : objectives_) {
        if (objective.id == current_act_objective_id_ && objective.status == "active") {
            objective.description = story_state.act_goal();
            break;
        }
    }
}

void QuestState::refresh_main_objective(const StoryState& story_state) {
    for (QuestObjective& objective : objectives_) {
        if (objective.id != main_objective_id_) {
            continue;
        }
        if (story_state.completed_checkpoints() >= story_state.total_acts()) {
            objective.description = "모든 단서가 모였다. 흑요 성문으로 향해 최후의 결전을 시작한다.";
            finale_ready_ = true;
        } else {
            objective.description =
                "현재 Act 목표를 완수하고 핵심 단서를 모아 흑요 성문 결전으로 이어지는 길을 연다.";
        }
        return;
    }
}

void QuestState::trim_completed_history() {
    const int max_completed = 12;
    while (completed_objective_count() > max_completed) {
        const auto it = std::find_if(objectives_.begin(), objectives_.end(), [](const QuestObjective& objective) {
            return objective.status == "completed" && objective.type != "main";
        });
        if (it == objectives_.end()) {
            break;
        }
        objectives_.erase(it);
    }
}
