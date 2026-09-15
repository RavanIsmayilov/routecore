#include "routecore/application/application.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <optional>
#include <sstream>
#include <unordered_map>
#include <CLI/CLI.hpp>
#include "routecore/import/network_import.hpp"
#include "routecore/presentation/output.hpp"

namespace routecore {

namespace {

struct InputOptions {
    std::string graph_path;
    std::string node_csv;
    std::string edge_csv;
};

struct ScenarioOptions {
    std::string scenario_path;
    std::vector<std::string> close_edges;
    std::vector<std::string> reopen_edges;
    std::vector<std::string> traffic_edges;
};

struct CommonRouteOptions {
    InputOptions input;
    ScenarioOptions scenario;
    std::string mode = "car";
    std::string preference = "shortest";
    std::string algorithm = "dijkstra";
    bool avoid_tolls = false;
    std::vector<std::string> avoid_types;
    bool json = false;
    bool detail = false;
    std::size_t max_explored = 2'000'000;
    double max_speed = 0.0;
};

NetworkData load_data(const InputOptions& options, const Limits& limits) {
    if (!options.graph_path.empty()) return load_json_network(options.graph_path, limits);
    if (!options.node_csv.empty() && !options.edge_csv.empty()) return load_csv_network(options.node_csv, options.edge_csv, limits);
    throw Error(ExitCode::arguments, "Provide --graph JSON or both --nodes and --edges CSV files");
}

void add_input_options(CLI::App& command, InputOptions& options) {
    command.add_option("--graph", options.graph_path, "JSON network file");
    command.add_option("--nodes", options.node_csv, "CSV nodes file");
    command.add_option("--edges", options.edge_csv, "CSV edges file");
}

void add_scenario_options(CLI::App& command, ScenarioOptions& options) {
    command.add_option("--scenario", options.scenario_path, "Scenario JSON file");
    command.add_option("--close", options.close_edges, "Close edge id");
    command.add_option("--reopen", options.reopen_edges, "Reopen edge id");
    command.add_option("--traffic", options.traffic_edges, "Traffic multiplier as edge=x");
}

void add_route_options(CLI::App& command, CommonRouteOptions& options) {
    add_input_options(command, options.input);
    add_scenario_options(command, options.scenario);
    command.add_option("--mode", options.mode, "car, bicycle, walk");
    command.add_option("--preference", options.preference, "shortest, fastest, avoid-tolls, balanced");
    command.add_option("--algo", options.algorithm, "dijkstra, astar, bidirectional");
    command.add_flag("--avoid-tolls", options.avoid_tolls, "Avoid toll edges");
    command.add_option("--avoid-road-type", options.avoid_types, "Avoid road type");
    command.add_flag("--json", options.json, "Print JSON");
    command.add_flag("--detail", options.detail, "Print detailed steps");
    command.add_option("--max-explored", options.max_explored, "Explored node limit");
    command.add_option("--max-speed", options.max_speed, "A* maximum speed in meters per second");
}

void apply_scenario(const Graph& graph, Scenario& scenario, const ScenarioOptions& options, const Limits& limits) {
    if (!options.scenario_path.empty()) scenario.load_json_file(graph, options.scenario_path, limits);
    for (const auto& id : options.close_edges) scenario.close(graph, id);
    for (const auto& id : options.reopen_edges) scenario.reopen(graph, id);
    for (const auto& item : options.traffic_edges) {
        const auto split = item.find('=');
        if (split == std::string::npos) throw Error(ExitCode::arguments, "--traffic must use edge=multiplier");
        scenario.traffic(graph, item.substr(0, split), std::stod(item.substr(split + 1)));
    }
}

RoutingOptions to_routing_options(const CommonRouteOptions& common, const Limits& limits) {
    RoutingOptions options;
    options.mode = parse_mode(common.mode);
    options.preference = parse_preference(common.preference);
    options.algorithm = parse_algorithm(common.algorithm);
    options.avoid_tolls = common.avoid_tolls || options.preference == Preference::avoid_tolls;
    options.maximum_explored_nodes = common.max_explored;
    options.maximum_spur_explored_nodes = limits.maximum_spur_explored_nodes;
    options.maximum_spur_evaluations = limits.maximum_spur_evaluations;
    options.maximum_speed_mps = common.max_speed;
    for (const auto& type : common.avoid_types) options.avoided_road_types.insert(type);
    return options;
}

NodeIndex nearest_node(const Graph& graph, Coordinates point, Mode mode, double radius) {
    if (!valid_coordinates(point)) throw Error(ExitCode::arguments, "Nearest coordinates are invalid");
    auto compatible = [&](NodeIndex index) {
        for (const auto arc : graph.outgoing(index)) {
            if (allows(graph.edges()[arc.edge], mode)) return true;
        }
        return false;
    };
    auto consider = [&](NodeIndex index, double& best, NodeIndex& best_node) {
        const auto coordinates = graph.nodes()[index].coordinates;
        if (!coordinates || !compatible(index)) return;
        const double distance = haversine_meters(point, *coordinates);
        if (distance < best) {
            best = distance;
            best_node = index;
        }
    };
    double best = infinity;
    NodeIndex best_node = invalid_index;
    if (graph.nodes().size() > 2'048) {
        constexpr double cell = 0.01;
        std::unordered_map<std::string, std::vector<NodeIndex>> grid;
        auto key = [&](Coordinates value) {
            const auto lat_cell = static_cast<int>(std::floor((value.latitude + 90.0) / cell));
            const auto lon_cell = static_cast<int>(std::floor((value.longitude + 180.0) / cell));
            return std::to_string(lat_cell) + ":" + std::to_string(lon_cell);
        };
        for (NodeIndex index = 0; index < graph.nodes().size(); ++index) {
            if (graph.nodes()[index].coordinates) grid[key(*graph.nodes()[index].coordinates)].push_back(index);
        }
        const int radius_cells = std::max(1, static_cast<int>(std::ceil(radius / 1000.0)));
        const int center_lat = static_cast<int>(std::floor((point.latitude + 90.0) / cell));
        const int center_lon = static_cast<int>(std::floor((point.longitude + 180.0) / cell));
        for (int dlat = -radius_cells; dlat <= radius_cells; ++dlat) {
            for (int dlon = -radius_cells; dlon <= radius_cells; ++dlon) {
                const auto found = grid.find(std::to_string(center_lat + dlat) + ":" + std::to_string(center_lon + dlon));
                if (found == grid.end()) continue;
                for (const auto index : found->second) consider(index, best, best_node);
            }
        }
    }
    if (best_node == invalid_index) {
        for (NodeIndex index = 0; index < graph.nodes().size(); ++index) consider(index, best, best_node);
    }
    if (best_node == invalid_index || best > radius) throw Error(ExitCode::no_route, "No compatible node found within radius");
    return best_node;
}

void print_route(const Graph& graph, const RouteResult& result, bool json, bool detail) {
    if (json) std::cout << route_to_json(graph, result).dump(2) << '\n';
    else std::cout << render_route_human(graph, result, detail);
}

}

int run_application(int argc, char** argv) {
    Limits limits;
    CLI::App app{"RouteCore routing CLI"};
    app.require_subcommand(1);

    CommonRouteOptions route_options;
    std::string route_source;
    std::string route_destination;
    auto* route_command = app.add_subcommand("route", "Calculate one route");
    add_route_options(*route_command, route_options);
    route_command->add_option("source", route_source, "Source node id")->required();
    route_command->add_option("destination", route_destination, "Destination node id")->required();
    route_command->callback([&] {
        Graph graph(load_data(route_options.input, limits));
        Scenario scenario(graph);
        apply_scenario(graph, scenario, route_options.scenario, limits);
        const auto result = route(graph, scenario, graph.require_node(route_source), graph.require_node(route_destination), to_routing_options(route_options, limits));
        print_route(graph, result, route_options.json, route_options.detail);
        if (!result.found) throw Error(ExitCode::no_route, result.no_route_reason);
    });

    CommonRouteOptions alternatives_options;
    std::string alternatives_source;
    std::string alternatives_destination;
    std::size_t count = 3;
    double max_ratio = 2.0;
    double max_overlap = 0.85;
    auto* alternatives_command = app.add_subcommand("alternatives", "Calculate loopless alternatives");
    add_route_options(*alternatives_command, alternatives_options);
    alternatives_command->add_option("source", alternatives_source)->required();
    alternatives_command->add_option("destination", alternatives_destination)->required();
    alternatives_command->add_option("--count", count, "Alternative count");
    alternatives_command->add_option("--max-route-cost-ratio", max_ratio, "Maximum cost ratio");
    alternatives_command->add_option("--max-overlap", max_overlap, "Maximum shared distance ratio");
    alternatives_command->callback([&] {
        Graph graph(load_data(alternatives_options.input, limits));
        Scenario scenario(graph);
        apply_scenario(graph, scenario, alternatives_options.scenario, limits);
        auto options = to_routing_options(alternatives_options, limits);
        options.maximum_alternatives = std::min(count, limits.maximum_alternative_routes);
        options.maximum_route_cost_ratio = max_ratio;
        options.maximum_overlap_ratio = max_overlap;
        const auto results = alternatives(graph, scenario, graph.require_node(alternatives_source), graph.require_node(alternatives_destination), options);
        if (alternatives_options.json) {
            nlohmann::json document = nlohmann::json::array();
            for (const auto& result : results) document.push_back(route_to_json(graph, result));
            std::cout << document.dump(2) << '\n';
        } else {
            std::cout << render_alternatives_human(graph, results);
        }
        if (results.empty() || !results.front().found) throw Error(ExitCode::no_route, "No alternatives found");
    });

    InputOptions inspect_input;
    std::string inspect_mode = "car";
    auto* inspect_command = app.add_subcommand("inspect", "Inspect a network");
    add_input_options(*inspect_command, inspect_input);
    inspect_command->add_option("--mode", inspect_mode);
    inspect_command->callback([&] {
        Graph graph(load_data(inspect_input, limits));
        std::cout << inspect_graph(graph, parse_mode(inspect_mode));
    });

    InputOptions validate_input;
    auto* validate_command = app.add_subcommand("validate", "Validate input network");
    add_input_options(*validate_command, validate_input);
    validate_command->callback([&] {
        validate_network(load_data(validate_input, limits), limits);
        std::cout << "Network is valid\n";
    });

    InputOptions nearest_input;
    std::string nearest_mode_text = "car";
    double lat = 0.0;
    double lon = 0.0;
    double radius = 1'000.0;
    auto* nearest_command = app.add_subcommand("nearest", "Find nearest compatible node");
    add_input_options(*nearest_command, nearest_input);
    nearest_command->add_option("--lat", lat)->required();
    nearest_command->add_option("--lon", lon)->required();
    nearest_command->add_option("--mode", nearest_mode_text);
    nearest_command->add_option("--radius", radius);
    nearest_command->callback([&] {
        Graph graph(load_data(nearest_input, limits));
        const auto index = nearest_node(graph, {lat, lon}, parse_mode(nearest_mode_text), radius);
        std::cout << graph.nodes()[index].id << '\n';
    });

    InputOptions scenario_input;
    ScenarioOptions scenario_options;
    auto* scenario_command = app.add_subcommand("scenario", "Apply scenario and report effects");
    add_input_options(*scenario_command, scenario_input);
    add_scenario_options(*scenario_command, scenario_options);
    scenario_command->callback([&] {
        Graph graph(load_data(scenario_input, limits));
        Scenario scenario(graph);
        apply_scenario(graph, scenario, scenario_options, limits);
        for (const auto& effect : scenario.effects(graph)) std::cout << effect << '\n';
    });

    CommonRouteOptions export_options;
    std::string export_source;
    std::string export_destination;
    std::string export_path;
    std::string export_format = "geojson";
    auto* export_command = app.add_subcommand("export", "Export a route");
    add_route_options(*export_command, export_options);
    export_command->add_option("source", export_source)->required();
    export_command->add_option("destination", export_destination)->required();
    export_command->add_option("--out", export_path)->required();
    export_command->add_option("--format", export_format);
    export_command->callback([&] {
        Graph graph(load_data(export_options.input, limits));
        Scenario scenario(graph);
        apply_scenario(graph, scenario, export_options.scenario, limits);
        const auto result = route(graph, scenario, graph.require_node(export_source), graph.require_node(export_destination), to_routing_options(export_options, limits));
        export_route_file(graph, result, export_path, export_format);
        std::cout << "Exported " << export_path << '\n';
    });

    app.add_subcommand("algorithms", "List algorithms")->callback([] { std::cout << algorithms_text(); });

    try {
        app.parse(argc, argv);
        return static_cast<int>(ExitCode::success);
    } catch (const CLI::ParseError& error) {
        const int code = app.exit(error);
        return code == 0 ? static_cast<int>(ExitCode::success) : static_cast<int>(ExitCode::arguments);
    } catch (const Error& error) {
        std::cerr << error.what() << '\n';
        return static_cast<int>(error.code());
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return static_cast<int>(ExitCode::general);
    }
}

}
