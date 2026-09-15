#include "routecore/graph/scenario.hpp"
#include <cmath>
#include <fstream>
#include <nlohmann/json.hpp>

namespace routecore {

Scenario::Scenario(const Graph& graph) {
    states_.reserve(graph.edges().size());
    for (const auto& edge : graph.edges()) states_.push_back({edge.enabled, edge.traffic_multiplier});
    base_ = states_;
}

void Scenario::close(const Graph& graph, std::string_view edge_id) {
    states_.at(graph.require_edge(edge_id)).enabled = false;
}

void Scenario::reopen(const Graph& graph, std::string_view edge_id) {
    states_.at(graph.require_edge(edge_id)).enabled = true;
}

void Scenario::traffic(const Graph& graph, std::string_view edge_id, double multiplier) {
    if (!std::isfinite(multiplier) || multiplier < 1.0) throw Error(ExitCode::arguments, "Traffic multiplier must be finite and at least 1");
    states_.at(graph.require_edge(edge_id)).traffic_multiplier = multiplier;
}

void Scenario::reset() { states_ = base_; }

void Scenario::load_json_file(const Graph& graph, const std::string& path, const Limits&) {
    std::ifstream input(path);
    if (!input) throw Error(ExitCode::arguments, "Cannot open scenario file: " + path);
    nlohmann::json document;
    input >> document;
    auto next = states_;
    if (document.contains("reset") && document.at("reset").get<bool>()) next = base_;
    if (document.contains("close")) {
        for (const auto& id : document.at("close")) next.at(graph.require_edge(id.get<std::string>())).enabled = false;
    }
    if (document.contains("reopen")) {
        for (const auto& id : document.at("reopen")) next.at(graph.require_edge(id.get<std::string>())).enabled = true;
    }
    if (document.contains("traffic")) {
        for (const auto& item : document.at("traffic")) {
            const auto id = item.at("edge").get<std::string>();
            const double multiplier = item.at("multiplier").get<double>();
            if (!std::isfinite(multiplier) || multiplier < 1.0) throw Error(ExitCode::arguments, "Traffic multiplier must be finite and at least 1 for edge " + id);
            next.at(graph.require_edge(id)).traffic_multiplier = multiplier;
        }
    }
    states_ = std::move(next);
}

const EdgeState& Scenario::state(EdgeIndex edge) const { return states_.at(edge); }

std::vector<std::string> Scenario::effects(const Graph& graph) const {
    std::vector<std::string> result;
    for (EdgeIndex index = 0; index < states_.size(); ++index) {
        if (states_[index].enabled != base_[index].enabled) result.push_back(graph.edges()[index].id + (states_[index].enabled ? " reopened" : " closed"));
        if (states_[index].traffic_multiplier != base_[index].traffic_multiplier) result.push_back(graph.edges()[index].id + " traffic x" + std::to_string(states_[index].traffic_multiplier));
    }
    return result;
}

}
