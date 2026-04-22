#pragma once

#include "config.hpp"
#include "knowledge_graph.hpp"

#include <string>

class ContextBuilder {
public:
    std::string build(const KnowledgeGraph& graph,
                      const std::string& anchor_node_id,
                      const std::string& player_id,
                      const AppConfig& config) const;
};

