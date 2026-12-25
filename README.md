# RouteCore

RouteCore is a C++20 command line routing engine for small and medium road network datasets. It reads a graph from JSON or CSV, validates the topology, applies optional scenario changes, and calculates routes for car, bicycle, and walking modes.

It also comes with a web console: pick two places on a map, compare the fastest, toll free, and shortest routes, close a street and watch the route change, and see how many junctions each algorithm has to check.

The project is meant as a compact routing core: load network data, choose a cost model, run a pathfinding algorithm, and print or export the result.

## Features

- Immutable graph storage with forward and reverse adjacency lists
- Per run scenario overlays for closed roads, reopened roads, and traffic multipliers
- Dijkstra, A*, bidirectional Dijkstra, and Yen alternatives
- Distance, time, toll aware, road type aware, and balanced routing preferences
- JSON, GeoJSON, and plain text output
- JSON and CSV imports with bounded validation errors
- HTTP API and a React console served by the same binary
- The same engine compiled to WebAssembly, so the console can run without a server
- CLI commands for routing, alternatives, inspection, validation, nearest node lookup, scenarios, export, and algorithm info

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

CMake fetches CLI11, nlohmann/json, fmt, cpp-httplib, and doctest through FetchContent.

Run the tests with:

```bash
ctest --test-dir build --output-on-failure
```

## Web Console

With Docker, the whole application starts with one command and opens at http://localhost:8080:

```bash
docker compose up --build
```

Without Docker, build the console, then let the binary serve it:

```bash
npm --prefix frontend ci
npm --prefix frontend run build
./build/routecore serve \
  --graph examples/networks/harbor-city.json \
  --backdrop examples/networks/harbor-city.backdrop.json \
  --web frontend/dist
```

For frontend work, keep `serve` running and start `npm --prefix frontend run dev`. Vite forwards `/api` to port 8080.

The console is built with React 19, TypeScript, Tailwind CSS 4, TanStack Query, and MapLibre GL.

### Without a Server

`npm --prefix frontend run build:demo` builds a static version that runs the C++ engine in the browser as WebAssembly. The compiled module is stored in `frontend/src/engine/wasm`. After changing the engine, rebuild it with Emscripten:

```bash
./scripts/build-wasm.sh
```

### Sample City

`harbor-city.json` is an invented city with 598 junctions and 917 roads. `python3 scripts/generate_city.py` creates it again with the same result.

## HTTP API

| Method | Path | Purpose |
| --- | --- | --- |
| GET | `/api/health` | Server status |
| GET | `/api/network` | Junctions, roads, and map backdrop |
| POST | `/api/plan` | Fastest, toll free, and shortest routes |
| POST | `/api/compare` | The same route solved by each algorithm |
| POST | `/api/nearest` | Closest junction to a coordinate |

`plan` and `compare` accept closed roads for that request only:

```bash
curl -X POST http://localhost:8080/api/plan \
  -H 'Content-Type: application/json' \
  -d '{"from": "n82", "to": "n421", "mode": "CAR", "closed": ["e809"]}'
```

## Quick Start

```bash
./build/routecore validate --graph examples/networks/city-grid.json
./build/routecore route --graph examples/networks/city-grid.json A D
```

The sample route prints the selected node and edge sequence, total distance, free flow time, estimated traffic time, algorithm name, mode, preference, and explored node count.

## Commands

```bash
./build/routecore route --graph examples/networks/city-grid.json A D
./build/routecore route --graph examples/networks/city-grid.json A D --algo astar --mode car --preference fastest
./build/routecore alternatives --graph examples/networks/city-grid.json A D --mode bicycle --count 3
./build/routecore inspect --graph examples/networks/city-grid.json --mode car
./build/routecore nearest --graph examples/networks/city-grid.json --lat 40.1 --lon 49.81 --mode walk --radius 1000
./build/routecore scenario --graph examples/networks/city-grid.json --scenario examples/scenarios/rush-hour.json
./build/routecore export --graph examples/networks/city-grid.json A D --out route.geojson --format geojson
./build/routecore algorithms
```

## Network Format

JSON input contains `nodes` and `edges` arrays. Node ids may be strings or integers and are normalized to strings.

```json
{
  "nodes": [
    {"id": "A", "name": "North Gate", "lat": 40.1, "lon": 49.8}
  ],
  "edges": [
    {
      "id": "AB",
      "source": "A",
      "destination": "B",
      "distance": 850,
      "free_flow_time": 70,
      "road_type": "arterial",
      "modes": ["CAR", "BICYCLE"],
      "toll": false,
      "bidirectional": true,
      "enabled": true,
      "traffic_multiplier": 1.0
    }
  ]
}
```

CSV input uses separate node and edge files. Node columns are `id,name,lat,lon`. Edge columns are `id,source,destination,distance,free_flow_time,road_type,modes,toll,bidirectional,enabled,traffic_multiplier`.

## Scenario Format

Scenarios are applied on top of the base graph for a single command run.

```json
{
  "reset": true,
  "close": ["AD"],
  "reopen": ["AB"],
  "traffic": [
    {"edge": "BC", "multiplier": 1.5}
  ]
}
```

Traffic multipliers must be finite and at least `1.0`.

## Routing Model

Shortest routing optimizes distance. Fastest routing optimizes traffic adjusted time. Cars use the free flow time of each road and its traffic multiplier. Bicycles and pedestrians move at a steady speed, 4.4 and 1.35 meters per second, and are not slowed by traffic. Toll avoidance either filters toll roads or applies a finite toll penalty depending on the selected options. Balanced routing combines distance, estimated time, and toll cost into one nonnegative score.

Dijkstra is the default. A* uses a haversine heuristic when graph coordinates are suitable and falls back to a zero heuristic when they are not. Bidirectional Dijkstra uses prebuilt reverse adjacency and falls back to regular Dijkstra when specific junctions or roads are blocked, as in the spur searches of Yen alternatives. Yen alternatives build loopless route options using bounded spur searches.

## Output

Route results include ordered nodes, ordered edges, distance, free flow time, estimated traffic time, selected mode, selected preference, algorithm, explored node count, geometry when available, warnings, and a no route reason when routing fails.

GeoJSON export writes a `LineString`. Every route node must have coordinates, except the same source and destination case, where the exporter writes a valid duplicate point line.

## Limits

Default limits are one million nodes, five million edges, two million explored nodes, twenty alternatives, fifty import errors, 256 MiB input files, ten thousand spur evaluations, and one hundred thousand explored nodes per spur.

## Exit Codes

`0` success, `1` general error, `2` argument error, `3` import validation error, `4` routing error, `5` no route, `6` export error.

## Credits

The console's visual style is adapted from a [Sitepeel](https://github.com/Josephbadigar/design-md) design description, licensed under CC BY 4.0.
