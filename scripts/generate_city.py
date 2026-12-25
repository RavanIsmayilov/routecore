from __future__ import annotations

import json
import math
import random
from dataclasses import dataclass, field
from pathlib import Path

ORIGIN_LAT, ORIGIN_LON = 40.372, 49.835
METERS_PER_LAT = 110_540
METERS_PER_LON = 111_320 * math.cos(math.radians(ORIGIN_LAT))

COLUMNS, ROWS, BLOCK = 34, 22, 210
MAIN_ROWS = {8: "Market Avenue", 13: "Garden Avenue", 18: "Hill Avenue"}
MAIN_COLUMNS = {3: "Mill Road", 9: "Museum Road", 15: "Station Road", 21: "Bridge Road", 27: "Castle Road", 32: "Lighthouse Road"}
STREET_NAMES = [
    "Almond", "Anchor", "Amber", "Baker", "Birch", "Canal", "Cedar", "Chapel", "Clover", "Copper",
    "Coral", "Cotton", "Elm", "Falcon", "Fern", "Fig", "Fountain", "Glass", "Granite", "Hazel",
    "Ivy", "Juniper", "Lantern", "Laurel", "Lemon", "Linen", "Maple", "Marble", "Meadow", "Mint",
    "Olive", "Orchard", "Pearl", "Pepper", "Pine", "Plum", "Poplar", "Quarry", "Rose", "Saffron",
    "Sail", "Silver", "Spruce", "Tailor", "Thyme", "Tulip", "Vine", "Walnut", "Willow", "Wren",
]
PARKS = [(-1500, 900, 430, 300), (1250, 1500, 520, 330), (200, -250, 260, 200)]
PLACES = {
    "Stadium": (-2500, -700), "North Gate": (2500, 1300), "Museum": (-1500, 480), "Central Station": (-420, 1000),
    "Market": (150, 350), "Old Town": (700, -750), "Hilltop": (1250, 1000), "Lighthouse": (3150, 500),
    "University": (-2700, 1200), "Hospital": (2050, 150), "Ferry Terminal": (-900, -1450), "Mill Quarter": (-3200, 250),
}

ROAD_SPEED = {"street": 8.5, "arterial": 14.5, "tollway": 26.0, "greenway": 5.0}
ROAD_MODES = {
    "street": ["CAR", "BICYCLE", "WALK"],
    "arterial": ["CAR", "BICYCLE", "WALK"],
    "tollway": ["CAR"],
    "greenway": ["BICYCLE", "WALK"],
}

Point = tuple[float, float]


@dataclass
class City:
    positions: dict[str, Point] = field(default_factory=dict)
    names: dict[str, str] = field(default_factory=dict)
    edges: list[dict] = field(default_factory=list)

    def connect(self, source: str, destination: str, road_type: str, name: str, stretch: float = 1.02) -> None:
        length = math.dist(self.positions[source], self.positions[destination]) * stretch
        self.edges.append({
            "id": f"e{len(self.edges)}",
            "source": source,
            "destination": destination,
            "distance": round(length, 1),
            "free_flow_time": round(length / ROAD_SPEED[road_type], 1),
            "road_type": road_type,
            "modes": ROAD_MODES[road_type],
            "toll": road_type == "tollway",
            "bidirectional": True,
            "enabled": True,
            "traffic_multiplier": 1.0,
            "metadata": {"name": name},
        })

    def nearest(self, point: Point, candidates) -> str:
        return min(candidates, key=lambda node: math.dist(self.positions[node], point))


def coast(x: float) -> float:
    return -1250 + 330 * math.sin(x / 900 + 0.6) + max(0, x - 1500) * 0.75 + max(0, -x - 2300) * 0.25


def inside_park(x: float, y: float) -> bool:
    return any(((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 < 1 for cx, cy, rx, ry in PARKS)


def warp(rng: random.Random, x: float, y: float) -> Point:
    shear = 0.10 * math.sin(x / 1500) + 0.12 * math.sin(y / 1300)
    return (
        x + 130 * math.sin(y / 700) + 90 * math.sin(x / 520 + 1) + shear * y * 0.6 + rng.uniform(-22, 22),
        y + 150 * math.sin(x / 950) + 60 * math.cos(y / 480) + rng.uniform(-22, 22),
    )


def row_name(row: int) -> str:
    return MAIN_ROWS.get(row, f"{STREET_NAMES[row]} Street")


def column_name(column: int) -> str:
    return MAIN_COLUMNS.get(column, f"{STREET_NAMES[ROWS + column % (len(STREET_NAMES) - ROWS)]} Lane")


def add_grid(city: City, rng: random.Random) -> dict[tuple[int, int], str]:
    grid: dict[tuple[int, int], str] = {}
    for column in range(COLUMNS):
        for row in range(ROWS):
            x, y = warp(rng, (column - COLUMNS / 2) * BLOCK, (row - ROWS / 2) * BLOCK)
            if y <= coast(x) + 70 or inside_park(x, y):
                continue
            node = f"n{len(grid)}"
            grid[column, row] = node
            city.positions[node] = (x, y)
            city.names[node] = f"{row_name(row)} and {column_name(column)}"
    for (column, row), node in grid.items():
        for right, up in ((1, 0), (0, 1)):
            neighbour = grid.get((column + right, row + up))
            if neighbour is None:
                continue
            main = row in MAIN_ROWS if right else column in MAIN_COLUMNS
            if not main and rng.random() < 0.17:
                continue
            city.connect(node, neighbour, "arterial" if main else "street", row_name(row) if right else column_name(column))
    return grid


def add_ring_road(city: City, grid: dict[tuple[int, int], str]) -> None:
    main_nodes = [node for (column, row), node in grid.items() if column in MAIN_COLUMNS or row in MAIN_ROWS]
    for index in range(61):
        t = index / 60
        node = f"r{index}"
        city.positions[node] = (-3700 + t * 7600, 700 + 1150 * math.sin(math.pi * t * 0.95 + 0.12) + 120 * math.sin(t * 9))
        city.names[node] = f"Ring Road, exit {index // 7 + 1}" if index % 7 == 3 else "Ring Road"
        if index:
            city.connect(f"r{index - 1}", node, "tollway", "Ring Road", 1.005)
        if index % 7 == 3:
            city.connect(node, city.nearest(city.positions[node], main_nodes), "arterial", f"Ring Road exit {index // 7 + 1}")


def add_seafront(city: City, grid: dict[tuple[int, int], str]) -> None:
    for index in range(52):
        x = -3500 + index * 140
        node = f"g{index}"
        city.positions[node] = (x, coast(x) + 28)
        city.names[node] = "Seafront Path"
        if index:
            city.connect(f"g{index - 1}", node, "greenway", "Seafront Path")
        if index % 4 == 1:
            city.connect(node, city.nearest(city.positions[node], grid.values()), "street", "Seafront Access")


def largest_component(city: City) -> set[str]:
    neighbours: dict[str, list[str]] = {node: [] for node in city.positions}
    for edge in city.edges:
        neighbours[edge["source"]].append(edge["destination"])
        neighbours[edge["destination"]].append(edge["source"])
    best: set[str] = set()
    remaining = set(neighbours)
    while remaining:
        stack = [next(iter(remaining))]
        component = set(stack)
        while stack:
            for node in neighbours[stack.pop()]:
                if node not in component:
                    component.add(node)
                    stack.append(node)
        remaining -= component
        best = max(best, component, key=len)
    return best


def to_lon_lat(x: float, y: float) -> list[float]:
    return [round(ORIGIN_LON + x / METERS_PER_LON, 6), round(ORIGIN_LAT + y / METERS_PER_LAT, 6)]


def network_document(city: City, places: dict[str, str]) -> dict:
    connected = largest_component(city)
    nodes = []
    for node, position in city.positions.items():
        if node not in connected:
            continue
        lon, lat = to_lon_lat(*position)
        item = {"id": node, "name": places.get(node, city.names[node]), "lat": lat, "lon": lon}
        if node in places:
            item["metadata"] = {"place": True}
        nodes.append(item)
    return {"nodes": nodes, "edges": [edge for edge in city.edges if edge["source"] in connected]}


def polygon(kind: str, ring: list[list[float]]) -> dict:
    return {
        "type": "Feature",
        "properties": {"kind": kind},
        "geometry": {"type": "Polygon", "coordinates": [[*ring, ring[0]]]},
    }


def backdrop_document() -> dict:
    shoreline = [to_lon_lat(x, coast(x)) for x in range(-14000, 14001, 60)]
    sea = polygon("water", [*shoreline, to_lon_lat(14000, -14000), to_lon_lat(-14000, -14000)])
    parks = [
        polygon("park", [
            to_lon_lat(cx + (rx - 60) * math.cos(step * math.tau / 48), cy + (ry - 60) * math.sin(step * math.tau / 48))
            for step in range(48)
        ])
        for cx, cy, rx, ry in PARKS
    ]
    return {"type": "FeatureCollection", "features": [sea, *parks]}


def main() -> None:
    rng = random.Random(11)
    city = City()
    grid = add_grid(city, rng)
    add_ring_road(city, grid)
    add_seafront(city, grid)
    connected = largest_component(city)
    candidates = [node for node in grid.values() if node in connected]
    places = {city.nearest(point, candidates): name for name, point in PLACES.items()}
    output = Path(__file__).resolve().parent.parent / "examples" / "networks"
    (output / "harbor-city.json").write_text(json.dumps(network_document(city, places), separators=(",", ":")) + "\n")
    (output / "harbor-city.backdrop.json").write_text(json.dumps(backdrop_document(), separators=(",", ":")) + "\n")


if __name__ == "__main__":
    main()
