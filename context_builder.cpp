#include "context_builder.hpp"

#include <algorithm>
#include <set>
#include <sstream>
#include <vector>

std::string ContextBuilder::build(const KnowledgeGraph& graph,
                                  const std::string& anchor_node_id,
                                  const std::string& player_id,
                                  const AppConfig& config) const {
    std::vector<GraphNode> candidates;
    std::set<std::string> seen_ids;

    const auto anchor = graph.get_node(anchor_node_id);
    if (anchor.has_value()) {
        candidates.push_back(anchor.value());
        seen_ids.insert(anchor->id);
    }

    for (const GraphNode& node : graph.recent_player_items(player_id, 4)) {
        if (seen_ids.insert(node.id).second) {
            candidates.push_back(node);
        }
    }

    for (const GraphNode& node : graph.neighbors_within(anchor_node_id, config.kg.bfs_depth)) {
        if (seen_ids.insert(node.id).second) {
            candidates.push_back(node);
        }
    }

    std::sort(candidates.begin(), candidates.end(), [](const GraphNode& left, const GraphNode& right) {
        return left.created_order > right.created_order;
    });

    std::ostringstream out;
    out << "KG 요약:\n";
    std::size_t current_length = out.str().size();
    const std::size_t budget = context_char_budget(config);

    for (const GraphNode& node : candidates) {
        const std::string line = "- " + summarize_node(node) + '\n';
        if (current_length + line.size() > budget) {
            break;
        }
        out << line;
        current_length += line.size();
    }

    return out.str();
}
