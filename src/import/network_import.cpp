#include "routecore/import/network_import.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <nlohmann/json.hpp>

namespace routecore {

namespace {

void check_file(const std::string& path, const Limits& limits) {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error) throw Error(ExitCode::arguments, "Cannot access file: " + path);
    if (size > limits.maximum_file_bytes) throw Error(ExitCode::arguments, "File is larger than configured limit: " + path);
}

std::string normalized_id(const nlohmann::json& value) {
    if (value.is_string()) return value.get<std::string>();
    if (value.is_number_integer()) return std::to_string(value.get<long long>());
    if (value.is_number_unsigned()) return std::to_string(value.get<unsigned long long>());
    throw Error(ExitCode::import, "Id must be string or integer");
}

std::uint8_t parse_modes_value(const nlohmann::json& value) {
    std::uint8_t modes = 0;
    if (!value.is_array()) throw Error(ExitCode::import, "modes must be an array");
    for (const auto& item : value) modes = static_cast<std::uint8_t>(modes | static_cast<std::uint8_t>(parse_mode(item.get<std::string>())));
    return modes;
}

std::uint8_t parse_modes_text(std::string text) {
    for (char& item : text) if (item == ';' || item == '|') item = ',';
    std::stringstream stream(text);
    std::string token;
    std::uint8_t modes = 0;
    while (std::getline(stream, token, ',')) {
        token.erase(std::remove_if(token.begin(), token.end(), [](unsigned char c) { return std::isspace(c) != 0; }), token.end());
        if (!token.empty()) modes = static_cast<std::uint8_t>(modes | static_cast<std::uint8_t>(parse_mode(token)));
    }
    return modes;
}

std::vector<std::string> csv_row(const std::string& line) {
    std::vector<std::string> row;
    std::string field;
    bool quoted = false;
    for (std::size_t index = 0; index < line.size(); ++index) {
        const char value = line[index];
        if (quoted && value == '"' && index + 1 < line.size() && line[index + 1] == '"') {
            field.push_back('"');
            ++index;
        } else if (value == '"') {
            quoted = !quoted;
        } else if (!quoted && value == ',') {
            row.push_back(field);
            field.clear();
        } else {
            field.push_back(value);
        }
    }
    row.push_back(field);
    if (quoted) throw Error(ExitCode::import, "Malformed CSV quoted field");
    return row;
}

std::unordered_map<std::string, std::size_t> header_map(const std::vector<std::string>& header) {
    std::unordered_map<std::string, std::size_t> result;
    for (std::size_t index = 0; index < header.size(); ++index) result.emplace(header[index], index);
    return result;
}

std::string get_cell(const std::vector<std::string>& row, const std::unordered_map<std::string, std::size_t>& header, const std::string& key) {
    const auto found = header.find(key);
    if (found == header.end() || found->second >= row.size()) return {};
    return row[found->second];
}

bool text_bool(std::string value, bool fallback) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (value.empty()) return fallback;
    if (value == "true" || value == "1" || value == "yes") return true;
    if (value == "false" || value == "0" || value == "no") return false;
    throw Error(ExitCode::import, "Invalid boolean value: " + value);
}

double text_double(const std::string& value, const std::string& field) {
    try {
        std::size_t parsed = 0;
        const double result = std::stod(value, &parsed);
        if (parsed != value.size() || !std::isfinite(result)) throw std::invalid_argument(field);
        return result;
    } catch (...) {
        throw Error(ExitCode::import, "Invalid numeric value for " + field + ": " + value);
    }
}

void collect(bool condition, std::vector<std::string>& errors, const std::string& message, const Limits& limits) {
    if (!condition) return;
    if (errors.size() < limits.maximum_import_errors) errors.push_back(message);
}

}

NetworkData parse_json_network(const nlohmann::json& document, const Limits& limits) {
    NetworkData data;
    if (!document.contains("nodes") || !document.contains("edges")) throw Error(ExitCode::import, "JSON graph must contain nodes and edges arrays");
    for (const auto& item : document.at("nodes")) {
        Node node;
        node.id = normalized_id(item.at("id"));
        node.name = item.value("name", node.id);
        if (item.contains("lat") && item.contains("lon")) {
            node.coordinates = Coordinates{item.at("lat").get<double>(), item.at("lon").get<double>()};
        } else if (item.contains("latitude") && item.contains("longitude")) {
            node.coordinates = Coordinates{item.at("latitude").get<double>(), item.at("longitude").get<double>()};
        }
        node.metadata = item.value("metadata", nlohmann::json::object());
        data.nodes.push_back(std::move(node));
    }
    std::unordered_map<std::string, NodeIndex> lookup;
    for (NodeIndex index = 0; index < data.nodes.size(); ++index) lookup.emplace(data.nodes[index].id, index);
    for (const auto& item : document.at("edges")) {
        const auto source = normalized_id(item.at("source"));
        const auto destination = normalized_id(item.at("destination"));
        Edge edge;
        edge.id = normalized_id(item.at("id"));
        edge.source = lookup.contains(source) ? lookup.at(source) : invalid_index;
        edge.destination = lookup.contains(destination) ? lookup.at(destination) : invalid_index;
        edge.distance = item.at("distance").get<double>();
        edge.free_flow_time = item.at("free_flow_time").get<double>();
        edge.road_type = item.value("road_type", "road");
        edge.modes = parse_modes_value(item.at("modes"));
        edge.toll = item.value("toll", false);
        edge.bidirectional = item.value("bidirectional", false);
        edge.enabled = item.value("enabled", true);
        edge.traffic_multiplier = item.value("traffic_multiplier", 1.0);
        edge.metadata = item.value("metadata", nlohmann::json::object());
        data.edges.push_back(std::move(edge));
    }
    validate_network(data, limits);
    return data;
}

NetworkData load_json_network(const std::string& path, const Limits& limits) {
    check_file(path, limits);
    std::ifstream input(path);
    if (!input) throw Error(ExitCode::arguments, "Cannot open graph file: " + path);
    nlohmann::json document;
    input >> document;
    return parse_json_network(document, limits);
}

NetworkData load_csv_network(const std::string& nodes_path, const std::string& edges_path, const Limits& limits) {
    check_file(nodes_path, limits);
    check_file(edges_path, limits);
    std::ifstream node_input(nodes_path);
    std::ifstream edge_input(edges_path);
    if (!node_input || !edge_input) throw Error(ExitCode::arguments, "Cannot open CSV input files");
    NetworkData data;
    std::string line;
    if (!std::getline(node_input, line)) throw Error(ExitCode::import, "Node CSV is empty");
    const auto node_header = header_map(csv_row(line));
    while (std::getline(node_input, line)) {
        if (line.empty()) continue;
        const auto row = csv_row(line);
        Node node;
        node.id = get_cell(row, node_header, "id");
        node.name = get_cell(row, node_header, "name");
        if (node.name.empty()) node.name = node.id;
        const auto lat = get_cell(row, node_header, "lat");
        const auto lon = get_cell(row, node_header, "lon");
        if (!lat.empty() || !lon.empty()) node.coordinates = Coordinates{text_double(lat, "lat"), text_double(lon, "lon")};
        data.nodes.push_back(std::move(node));
    }
    std::unordered_map<std::string, NodeIndex> lookup;
    for (NodeIndex index = 0; index < data.nodes.size(); ++index) lookup.emplace(data.nodes[index].id, index);
    if (!std::getline(edge_input, line)) throw Error(ExitCode::import, "Edge CSV is empty");
    const auto edge_header = header_map(csv_row(line));
    while (std::getline(edge_input, line)) {
        if (line.empty()) continue;
        const auto row = csv_row(line);
        const auto source = get_cell(row, edge_header, "source");
        const auto destination = get_cell(row, edge_header, "destination");
        Edge edge;
        edge.id = get_cell(row, edge_header, "id");
        edge.source = lookup.contains(source) ? lookup.at(source) : invalid_index;
        edge.destination = lookup.contains(destination) ? lookup.at(destination) : invalid_index;
        edge.distance = text_double(get_cell(row, edge_header, "distance"), "distance");
        edge.free_flow_time = text_double(get_cell(row, edge_header, "free_flow_time"), "free_flow_time");
        edge.road_type = get_cell(row, edge_header, "road_type");
        if (edge.road_type.empty()) edge.road_type = "road";
        edge.modes = parse_modes_text(get_cell(row, edge_header, "modes"));
        edge.toll = text_bool(get_cell(row, edge_header, "toll"), false);
        edge.bidirectional = text_bool(get_cell(row, edge_header, "bidirectional"), false);
        edge.enabled = text_bool(get_cell(row, edge_header, "enabled"), true);
        const auto traffic = get_cell(row, edge_header, "traffic_multiplier");
        edge.traffic_multiplier = traffic.empty() ? 1.0 : text_double(traffic, "traffic_multiplier");
        data.edges.push_back(std::move(edge));
    }
    validate_network(data, limits);
    return data;
}

void validate_network(const NetworkData& data, const Limits& limits) {
    std::vector<std::string> errors;
    collect(data.nodes.empty(), errors, "Graph must contain at least one node", limits);
    collect(data.edges.empty(), errors, "Graph must contain at least one edge", limits);
    collect(data.nodes.size() > limits.maximum_nodes, errors, "Node count exceeds configured limit", limits);
    collect(data.edges.size() > limits.maximum_edges, errors, "Edge count exceeds configured limit", limits);
    std::unordered_set<std::string> nodes;
    for (const auto& node : data.nodes) {
        collect(node.id.empty(), errors, "Node id cannot be empty", limits);
        collect(!nodes.insert(node.id).second, errors, "Duplicate node id: " + node.id, limits);
        collect(node.coordinates && !valid_coordinates(*node.coordinates), errors, "Invalid coordinates for node: " + node.id, limits);
    }
    std::unordered_set<std::string> edges;
    std::uint8_t usable_modes = 0;
    for (const auto& edge : data.edges) {
        collect(edge.id.empty(), errors, "Edge id cannot be empty", limits);
        collect(!edges.insert(edge.id).second, errors, "Duplicate edge id: " + edge.id, limits);
        collect(edge.source == invalid_index || edge.source >= data.nodes.size(), errors, "Missing source reference for edge: " + edge.id, limits);
        collect(edge.destination == invalid_index || edge.destination >= data.nodes.size(), errors, "Missing destination reference for edge: " + edge.id, limits);
        collect(!nonnegative_finite(edge.distance) || edge.distance <= 0.0, errors, "Edge distance must be positive: " + edge.id, limits);
        collect(!nonnegative_finite(edge.free_flow_time), errors, "Edge free-flow time must be nonnegative: " + edge.id, limits);
        collect(edge.modes == 0, errors, "Edge must allow at least one mode: " + edge.id, limits);
        collect(!std::isfinite(edge.traffic_multiplier) || edge.traffic_multiplier < 1.0, errors, "Traffic multiplier must be at least 1: " + edge.id, limits);
        if (edge.enabled) usable_modes = static_cast<std::uint8_t>(usable_modes | edge.modes);
    }
    collect(usable_modes == 0, errors, "Graph has no usable enabled edge for any mode", limits);
    if (!errors.empty()) {
        std::string message = "Import validation failed";
        for (const auto& error : errors) message += "\n" + error;
        throw Error(ExitCode::import, message);
    }
}

}
