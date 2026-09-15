#include "routecore/export/route_export.hpp"
#include <fstream>

namespace routecore {

nlohmann::json route_to_json(const Graph& graph, const RouteResult& result) {
    nlohmann::json document;
    document["found"] = result.found;
    document["algorithm"] = result.algorithm;
    document["mode"] = name(result.mode);
    document["preference"] = name(result.preference);
    document["distance_meters"] = result.distance;
    document["free_flow_seconds"] = result.free_flow_time;
    document["estimated_seconds"] = result.estimated_time;
    document["explored_nodes"] = result.explored_nodes;
    document["warnings"] = result.warnings;
    document["no_route_reason"] = result.no_route_reason;
    document["nodes"] = nlohmann::json::array();
    for (const auto node : result.path.nodes) document["nodes"].push_back(graph.nodes()[node].id);
    document["edges"] = nlohmann::json::array();
    for (const auto edge : result.path.edges) document["edges"].push_back(graph.edges()[edge].id);
    document["geometry"] = nlohmann::json::array();
    for (const auto point : result.geometry) document["geometry"].push_back({{"lat", point.latitude}, {"lon", point.longitude}});
    return document;
}

nlohmann::json route_to_geojson(const Graph& graph, const RouteResult& result) {
    if (!result.found) throw Error(ExitCode::export_error, "Cannot export GeoJSON for an unfound route");
    if (result.path.nodes.size() > 1 && result.geometry.size() != result.path.nodes.size()) throw Error(ExitCode::export_error, "GeoJSON export requires coordinates for every route node");
    nlohmann::json coordinates = nlohmann::json::array();
    if (result.path.nodes.size() == 1) {
        const auto point = graph.nodes()[result.path.nodes.front()].coordinates;
        if (!point) throw Error(ExitCode::export_error, "GeoJSON export requires source coordinates");
        coordinates.push_back({point->longitude, point->latitude});
        coordinates.push_back({point->longitude, point->latitude});
    } else {
        for (const auto point : result.geometry) coordinates.push_back({point.longitude, point.latitude});
    }
    return {
        {"type", "Feature"},
        {"properties", {
            {"algorithm", result.algorithm},
            {"mode", name(result.mode)},
            {"distance_meters", result.distance},
            {"estimated_seconds", result.estimated_time}
        }},
        {"geometry", {{"type", "LineString"}, {"coordinates", coordinates}}}
    };
}

void export_route_file(const Graph& graph, const RouteResult& result, const std::string& path, const std::string& format) {
    std::ofstream output(path);
    if (!output) throw Error(ExitCode::export_error, "Cannot open export path: " + path);
    if (format == "geojson") output << route_to_geojson(graph, result).dump(2) << '\n';
    else if (format == "json") output << route_to_json(graph, result).dump(2) << '\n';
    else throw Error(ExitCode::arguments, "Unknown export format: " + format);
}

}
