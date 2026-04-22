#pragma once

#include "models.hpp"
#include "simple_json.hpp"

#include <map>
#include <optional>
#include <string>
#include <vector>

struct GraphNode {
    std::string id;
    NodeType type;
    std::map<std::string, std::string> attributes;
    int created_order = 0;
};

struct GraphEdge {
    std::string from;
    std::string to;
    std::string relation;
};

class KnowledgeGraph {
public:
    void add_or_update_node(NodeType type,
                            const std::string& id,
                            const std::map<std::string, std::string>& attributes);

    void add_edge(const std::string& from, const std::string& to, const std::string& relation);

    bool has_node(const std::string& id) const;
    std::optional<GraphNode> get_node(const std::string& id) const;

    std::vector<GraphNode> neighbors_within(const std::string& node_id, int depth = 1) const;
    std::vector<GraphNode> recent_player_items(const std::string& player_id, std::size_t limit) const;
    std::vector<GraphEdge> outgoing_edges(const std::string& node_id) const;
    std::vector<GraphEdge> incoming_edges(const std::string& node_id) const;

    std::size_t node_count() const;
    std::size_t edge_count() const;

    simple_json::Value to_dict() const;
    static KnowledgeGraph from_dict(const simple_json::Value& value);

    static std::string node_type_to_string(NodeType type);
    static NodeType node_type_from_string(const std::string& type_name);

private:
    std::vector<const GraphEdge*> adjacent_edges(const std::string& node_id) const;
    void validate_relation(const std::string& relation) const;

    std::map<std::string, GraphNode> nodes_;
    std::vector<GraphEdge> edges_;
    int next_created_order_ = 1;
};

std::string summarize_node(const GraphNode& node);

