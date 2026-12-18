import json
import math
import os
import struct
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))
MODEL_DIR = os.path.join(ROOT, "Assets", "Models")
OUT_DIR = os.path.join(MODEL_DIR, "converted")

os.makedirs(OUT_DIR, exist_ok=True)

COMPONENTS = {
    5120: ("b", 1),
    5121: ("B", 1),
    5122: ("h", 2),
    5123: ("H", 2),
    5125: ("I", 4),
    5126: ("f", 4),
}

TYPE_COUNTS = {
    "SCALAR": 1,
    "VEC2": 2,
    "VEC3": 3,
    "VEC4": 4,
    "MAT2": 4,
    "MAT3": 9,
    "MAT4": 16,
}

def identity():
    return [
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        0,0,0,1
    ]

def multiply(a, b):
    out = [0.0] * 16
    for c in range(4):
        for r in range(4):
            out[c*4+r] = sum(
                a[k*4+r] * b[c*4+k] for k in range(4)
            )
    return out

def node_matrix(node):
    if "matrix" in node:
        return node["matrix"]

    t = node.get("translation", [0, 0, 0])
    s = node.get("scale", [1, 1, 1])
    q = node.get("rotation", [0, 0, 0, 1])

    x, y, z, w = q

    rotation = [
        1-2*y*y-2*z*z, 2*x*y+2*w*z, 2*x*z-2*w*y, 0,
        2*x*y-2*w*z, 1-2*x*x-2*z*z, 2*y*z+2*w*x, 0,
        2*x*z+2*w*y, 2*y*z-2*w*x, 1-2*x*x-2*y*y, 0,
        0, 0, 0, 1
    ]

    scale = [
        s[0],0,0,0,
        0,s[1],0,0,
        0,0,s[2],0,
        0,0,0,1
    ]

    translation = identity()
    translation[12:15] = t

    return multiply(translation, multiply(rotation, scale))

def transform_position(m, p):
    x, y, z = p
    return (
        m[0]*x + m[4]*y + m[8]*z + m[12],
        m[1]*x + m[5]*y + m[9]*z + m[13],
        m[2]*x + m[6]*y + m[10]*z + m[14]
    )

def read_glb(path):
    with open(path, "rb") as f:
        magic, version, total = struct.unpack("<4sII", f.read(12))
        if magic != b"glTF" or version != 2:
            raise ValueError("Not a valid GLB 2.0 file")

        document = None
        binary = b""

        while f.tell() < total:
            size, chunk_type = struct.unpack("<II", f.read(8))
            chunk = f.read(size)

            if chunk_type == 0x4E4F534A:
                document = json.loads(chunk.decode("utf-8").rstrip(" \t\r\n\0"))
            elif chunk_type == 0x004E4942:
                binary = chunk

    if document is None:
        raise ValueError("GLB has no JSON chunk")

    return document, binary

def accessor_data(doc, binary, accessor_index):
    accessor = doc["accessors"][accessor_index]

    if "sparse" in accessor:
        raise ValueError("Sparse accessors are not supported by this converter")

    component_type = accessor["componentType"]
    fmt, component_size = COMPONENTS[component_type]
    component_count = TYPE_COUNTS[accessor["type"]]
    count = accessor["count"]

    if "bufferView" not in accessor:
        return [[0] * component_count for _ in range(count)]

    view = doc["bufferViews"][accessor["bufferView"]]
    start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    stride = view.get("byteStride", component_size * component_count)

    result = []
    for i in range(count):
        offset = start + i * stride
        values = struct.unpack_from(
            "<" + fmt * component_count,
            binary,
            offset
        )
        result.append(values)

    return result

def material_color(doc, material_index):
    materials = doc.get("materials", [])

    if material_index is None or material_index >= len(materials):
        return (0.72, 0.72, 0.72)

    pbr = materials[material_index].get("pbrMetallicRoughness", {})
    color = pbr.get("baseColorFactor", [0.72, 0.72, 0.72, 1.0])

    return tuple(max(0.0, min(1.0, float(v))) for v in color[:3])

def convert(path, output_path):
    doc, binary = read_glb(path)
    vertices = []

    def add_mesh(mesh_index, world_matrix):
        mesh = doc["meshes"][mesh_index]

        for primitive in mesh.get("primitives", []):
            if primitive.get("mode", 4) not in (4, 5, 6):
                continue

            attributes = primitive.get("attributes", {})
            if "POSITION" not in attributes:
                continue

            positions = accessor_data(
                doc, binary, attributes["POSITION"]
            )

            transformed = [
                transform_position(world_matrix, p[:3])
                for p in positions
            ]

            if "indices" in primitive:
                raw_indices = accessor_data(
                    doc, binary, primitive["indices"]
                )
                indices = [int(v[0]) for v in raw_indices]
            else:
                indices = list(range(len(transformed)))

            mode = primitive.get("mode", 4)

            if mode == 5:
                triangles = []
                for i in range(len(indices) - 2):
                    if i % 2 == 0:
                        triangles.extend(indices[i:i+3])
                    else:
                        triangles.extend([indices[i+1], indices[i], indices[i+2]])
                indices = triangles

            elif mode == 6:
                triangles = []
                for i in range(1, len(indices) - 1):
                    triangles.extend([indices[0], indices[i], indices[i+1]])
                indices = triangles

            color = material_color(doc, primitive.get("material"))

            for i in range(0, len(indices) - 2, 3):
                for index in indices[i:i+3]:
                    if index < 0 or index >= len(transformed):
                        continue

                    x, y, z = transformed[index]
                    vertices.append((x, y, z, *color))

    nodes = doc.get("nodes", [])
    scenes = doc.get("scenes", [])

    if nodes and scenes:
        scene_index = doc.get("scene", 0)
        roots = scenes[scene_index].get("nodes", [])

        def visit(node_index, parent):
            node = nodes[node_index]
            world = multiply(parent, node_matrix(node))

            if "mesh" in node:
                add_mesh(node["mesh"], world)

            for child in node.get("children", []):
                visit(child, world)

        for root in roots:
            visit(root, identity())
    else:
        for mesh_index in range(len(doc.get("meshes", []))):
            add_mesh(mesh_index, identity())

    if not vertices:
        raise ValueError("No triangle geometry found")

    mins = [min(v[i] for v in vertices) for i in range(3)]
    maxs = [max(v[i] for v in vertices) for i in range(3)]

    with open(output_path, "wb") as f:
        f.write(struct.pack(
            "<4sII6f",
            b"GMBT",
            1,
            len(vertices),
            *(mins + maxs)
        ))

        for vertex in vertices:
            f.write(struct.pack("<6f", *vertex))

    print(
        f"CONVERTED: {os.path.basename(path)} "
        f"-> {os.path.basename(output_path)} "
        f"({len(vertices)} triangle vertices)"
    )

def main():
    jobs = [
        ("gambit_starter_world_map.glb", "map.gmesh"),
        ("NPCs/player_young_noble.glb", "player.gmesh"),
    ]

    npc_names = [
        "captain_elara_guard",
        "town_guard",
        "royal_guard",
        "merchant_mara",
        "blacksmith_bram",
        "healer_lyra",
        "scholar_oren",
        "farmer_tomas",
        "innkeeper_bella",
        "royal_messenger",
        "noble_heir_adrien",
        "wandering_mage",
        "village_child",
        "travelling_bard",
        "royal_councillor",
    ]

    for name in npc_names:
        jobs.append((f"NPCs/{name}.glb", f"{name}.gmesh"))

    failures = []

    for source, destination in jobs:
        source_path = os.path.join(MODEL_DIR, source)
        output_path = os.path.join(OUT_DIR, destination)

        if not os.path.isfile(source_path):
            print("MISSING:", source)
            failures.append(source)
            continue

        try:
            convert(source_path, output_path)
        except Exception as exc:
            print("FAILED:", source, "-", exc)
            failures.append(source)

    print()
    print("Converted:", len(jobs) - len(failures), "/", len(jobs))

    if failures:
        print("Failed files:", ", ".join(failures))
        sys.exit(1)

if __name__ == "__main__":
    main()
