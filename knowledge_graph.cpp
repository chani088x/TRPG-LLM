#include "knowledge_graph.hpp"

#include <algorithm>
#include <queue>
#include <set>
#include <stdexcept>

namespace {

const std::set<std::string>& allowed_relations() {
    static const std::set<std::string> relations {
        "drops",
        "has_effect",
        "counters",
        "has",
        "found_in",
        "visited"
    };
    return relations;
}

}  // namespace

void KnowledgeGraph::add_or_update_node(NodeType type,
                                        const std::string& id,
                                        const std::map<std::string, std::string>& attributes) {
    auto it = nodes_.find(id);
    if (it == nodes_.end()) {
        GraphNode node;
        node.id = id;
        node.type = type;
        node.attributes = attributes;
        node.created_order = next_created_order_++;
        nodes_.emplace(id, std::move(node));
        return;
    }

    it->second.type = type;
    for (const auto& [key, value] : attributes) {
        it->second.attributes[key] = value;
    }
}

void KnowledgeGraph::add_edge(const std::string& from, const std::string& to, const std::string& relation) {
    validate_relation(relation);
    if (!has_node(from) || !has_node(to)) {
        throw std::invalid_argument("Cannot add edge for missing node(s): " + from + " -> " + to);
    }
    const auto duplicate = std::find_if(edges_.begin(), edges_.end(), [&](const GraphEdge& edge) {
        return edge.from == from && edge.to == to && edge.relation == relation;
    });
    if (duplicate != edges_.end()) {
        return;
    }
    edges_.push_back(GraphEdge {from, to, relation});
}

bool KnowledgeGraph::has_node(const std::string& id) const {
    return nodes_.find(id) != nodes_.end();
}

std::optional<GraphNode> KnowledgeGraph::get_node(const std::string& id) const {
    const auto it = nodes_.find(id);
    if (it == nodes_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<GraphNode> KnowledgeGraph::neighbors_within(const std::string& node_id, int depth) const {
    if (!has_node(node_id) || depth < 1) {
        return {};
    }

    std::queue<std::pair<std::string, int>> frontier;
    std::set<std::string> visited;
    frontier.push({node_id, 0});
    visited.insert(node_id);

    std::vector<GraphNode> results;
    while (!frontier.empty()) {
        const auto [current_id, current_depth] = frontier.front();
        frontier.pop();
        if (current_depth >= depth) {
            continue;
        }

        for (const GraphEdge* edge : adjacent_edges(current_id)) {
            const std::string next_id = edge->from == current_id ? edge->to : edge->from;
            if (visited.insert(next_id).second) {
                frontier.push({next_id, current_depth + 1});
                results.push_back(nodes_.at(next_id));
            }
        }
    }

    return results;
}

std::vector<GraphNode> KnowledgeGraph::recent_player_items(const std::string& player_id, std::size_t limit) const {
    std::vector<GraphNode> items;
    for (const GraphEdge& edge : edges_) {
        if (edge.from != player_id || edge.relation != "has") {
            continue;
        }
        const auto node_it = nodes_.find(edge.to);
        if (node_it != nodes_.end() && node_it->second.type == NodeType::Item) {
            items.push_back(node_it->second);
        }
    }
    std::sort(items.begin(), items.end(), [](const GraphNode& left, const GraphNode& right) {
        return left.created_order > right.created_order;
    });
    if (items.size() > limit) {
        items.resize(limit);
    }
    return items;
}

std::vector<GraphEdge> KnowledgeGraph::outgoing_edges(const std::string& node_id) const {
    std::vector<GraphEdge> result;
    for (const GraphEdge& edge : edges_) {
        if (edge.from == node_id) {
            result.push_back(edge);
        }
    }
    return result;
}

std::vector<GraphEdge> KnowledgeGraph::incoming_edges(const std::string& node_id) const {
    std::vector<GraphEdge> result;
    for (const GraphEdge& edge : edges_) {
        if (edge.to == node_id) {
            result.push_back(edge);
        }
    }
    return result;
}

std::size_t KnowledgeGraph::node_count() const {
    return nodes_.size();
}

std::size_t KnowledgeGraph::edge_count() const {
    return edges_.size();
}

simple_json::Value KnowledgeGraph::to_dict() const {
    simple_json::Value::Array nodes_json;
    for (const auto& [id, node] : nodes_) {
        (void)id;
        simple_json::Value::Object node_object;
        node_object["id"] = node.id;
        node_object["type"] = node_type_to_string(node.type);
        node_object["created_order"] = node.created_order;

        simple_json::Value::Object attrs;
        for (const auto& [key, value] : node.attributes) {
            attrs[key] = value;
        }
        node_object["attributes"] = attrs;
        nodes_json.emplace_back(node_object);
    }

    simple_json::Value::Array edges_json;
    for (const GraphEdge& edge : edges_) {
        simple_json::Value::Object edge_object;
        edge_object["from"] = edge.from;
        edge_object["to"] = edge.to;
        edge_object["relation"] = edge.relation;
        edges_json.emplace_back(edge_object);
    }

    simple_json::Value::Object root;
    root["nodes"] = nodes_json;
    root["edges"] = edges_json;
    return root;
}

KnowledgeGraph KnowledgeGraph::from_dict(const simple_json::Value& value) {
    if (!value.is_object()) {
        throw std::runtime_error("KnowledgeGraph::from_dict expected an object");
    }
    KnowledgeGraph graph;
    const auto& root = value.as_object();
    const auto& nodes = root.at("nodes").as_array();
    const auto& edges = root.at("edges").as_array();

    int max_created_order = 0;
    for (const simple_json::Value& node_value : nodes) {
        const auto& node_object = node_value.as_object();
        std::map<std::string, std::string> attributes;
        for (const auto& [key, attribute_value] : node_object.at("attributes").as_object()) {
            attributes[key] = attribute_value.as_string();
        }
        graph.add_or_update_node(node_type_from_string(node_object.at("type").as_string()),
                                 node_object.at("id").as_string(),
                                 attributes);
        GraphNode& stored = graph.nodes_.at(node_object.at("id").as_string());
        stored.created_order = static_cast<int>(node_object.at("created_order").as_number());
        max_created_order = std::max(max_created_order, stored.created_order);
    }

    for (const simple_json::Value& edge_value : edges) {
        const auto& edge_object = edge_value.as_object();
        graph.add_edge(edge_object.at("from").as_string(),
                       edge_object.at("to").as_string(),
                       edge_object.at("relation").as_string());
    }

    graph.next_created_order_ = max_created_order + 1;
    return graph;
}

std::string KnowledgeGraph::node_type_to_string(NodeType type) {
    switch (type) {
        case NodeType::Item:
            return "Item";
        case NodeType::Monster:
            return "Monster";
        case NodeType::Player:
            return "Player";
        case NodeType::Location:
            return "Location";
        case NodeType::Effect:
            return "Effect";
    }
    throw std::runtime_error("Unknown NodeType");
}

NodeType KnowledgeGraph::node_type_from_string(const std::string& type_name) {
    if (type_name == "Item") {
        return NodeType::Item;
    }
    if (type_name == "Monster") {
        return NodeType::Monster;
    }
    if (type_name == "Player") {
        return NodeType::Player;
    }
    if (type_name == "Location") {
        return NodeType::Location;
    }
    if (type_name == "Effect") {
        return NodeType::Effect;
    }
    throw std::runtime_error("Unknown node type: " + type_name);
}

std::vector<const GraphEdge*> KnowledgeGraph::adjacent_edges(const std::string& node_id) const {
    std::vector<const GraphEdge*> edges;
    for (const GraphEdge& edge : edges_) {
        if (edge.from == node_id || edge.to == node_id) {
            edges.push_back(&edge);
        }
    }
    return edges;
}

void KnowledgeGraph::validate_relation(const std::string& relation) const {
    if (allowed_relations().find(relation) == allowed_relations().end()) {
        throw std::invalid_argument("Unsupported edge relation: " + relation);
    }
}

std::string summarize_node(const GraphNode& node) {
    const auto attribute_or = [&](const std::string& key, const std::string& fallback) {
        const auto it = node.attributes.find(key);
        if (it == node.attributes.end() || it->second.empty()) {
            return fallback;
        }
        return it->second;
    };

    switch (node.type) {
        case NodeType::Item:
            return "아이템 " + attribute_or("name", node.id) + " (" +
                   attribute_or("type", "unknown") + ", " +
                   attribute_or("rarity", "unknown") + "): " +
                   attribute_or("effect_summary", "효과 미상") +
                   " [적용=" + attribute_or("effect_application", "unknown") +
                   ", 대상=" + attribute_or("effect_stat", "unknown") +
                   ", 수치=" + attribute_or("effect_delta", "0") +
                   ", 지속턴=" + attribute_or("effect_duration_turns", "0") + "]";
        case NodeType::Monster:
            return "몬스터 정의 " + attribute_or("name", node.id) + " (" +
                   attribute_or("monster_type", "unknown") + ", role=" +
                   attribute_or("role", "unknown") + ", threat=" +
                   attribute_or("threat_level", "unknown") + ", hp_tier=" +
                   attribute_or("hp_tier", "unknown") + ", atk_tier=" +
                   attribute_or("attack_tier", "unknown") + ", def_tier=" +
                   attribute_or("defense_tier", "unknown") + ", spd_tier=" +
                   attribute_or("speed_tier", "unknown") + ")";
        case NodeType::Player:
            return "플레이어 " + attribute_or("name", node.id) + " (hp=" +
                   attribute_or("current_hp", attribute_or("hp", "미상")) + "/" +
                   attribute_or("max_hp", attribute_or("hp", "미상")) + ", atk=" +
                   attribute_or("attack", "미상") + ", def=" +
                   attribute_or("defense", "미상") + ", level=" +
                   attribute_or("level", "미상") + ")";
        case NodeType::Location:
            return "장소 " + attribute_or("name", node.id) + " (환경=" +
                   attribute_or("biome", "미상") + ")";
        case NodeType::Effect:
            return "효과 " + attribute_or("source_item_name", node.id) + ": " +
                   attribute_or("summary", "미상") +
                   " [적용=" + attribute_or("effect_application", "unknown") +
                   ", 대상=" + attribute_or("effect_stat", "unknown") +
                   ", 수치=" + attribute_or("delta", "0") +
                   ", 지속턴=" + attribute_or("duration_turns", "0") + "]";
    }
    throw std::runtime_error("Unknown NodeType");
}
