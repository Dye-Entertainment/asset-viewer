"""Writes small glTF cubes with known faults, used as viewer samples and as mesh-check test data."""
import base64
import json
import os
import struct
import sys

FACES = [
    ((1, 0, 0), (0, 1, 0), (0, 0, 1)),
    ((-1, 0, 0), (0, 0, 1), (0, 1, 0)),
    ((0, 1, 0), (0, 0, 1), (1, 0, 0)),
    ((0, -1, 0), (1, 0, 0), (0, 0, 1)),
    ((0, 0, 1), (1, 0, 0), (0, 1, 0)),
    ((0, 0, -1), (0, 1, 0), (1, 0, 0)),
]


def write_gltf(path, positions, normals, uvs, indices):
    data = b"".join(struct.pack("<3f", *p) for p in positions)
    normal_offset = len(data)
    data += b"".join(struct.pack("<3f", *n) for n in normals)
    uv_offset = len(data)
    data += b"".join(struct.pack("<2f", *uv) for uv in uvs)
    index_offset = len(data)
    data += b"".join(struct.pack("<I", i) for i in indices)

    count = len(positions)
    name = os.path.splitext(os.path.basename(path))[0]
    document = {
        "asset": {"version": "2.0"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0}],
        "meshes": [{
            "name": name,
            "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2}, "indices": 3}],
        }],
        "buffers": [{
            "byteLength": len(data),
            "uri": "data:application/octet-stream;base64," + base64.b64encode(data).decode(),
        }],
        "bufferViews": [
            {"buffer": 0, "byteOffset": 0, "byteLength": normal_offset},
            {"buffer": 0, "byteOffset": normal_offset, "byteLength": uv_offset - normal_offset},
            {"buffer": 0, "byteOffset": uv_offset, "byteLength": index_offset - uv_offset},
            {"buffer": 0, "byteOffset": index_offset, "byteLength": len(data) - index_offset},
        ],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": count, "type": "VEC3",
             "min": [min(p[k] for p in positions) for k in range(3)],
             "max": [max(p[k] for p in positions) for k in range(3)]},
            {"bufferView": 1, "componentType": 5126, "count": count, "type": "VEC3"},
            {"bufferView": 2, "componentType": 5126, "count": count, "type": "VEC2"},
            {"bufferView": 3, "componentType": 5125, "count": len(indices), "type": "SCALAR"},
        ],
    }
    with open(path, "w") as output:
        json.dump(document, output)


def cube():
    positions, normals, uvs, indices = [], [], [], []
    for normal, u_axis, v_axis in FACES:
        base = len(positions)
        for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            positions.append(tuple(0.5 * normal[k] + 0.5 * a * u_axis[k] + 0.5 * b * v_axis[k] for k in range(3)))
            normals.append(normal)
            uvs.append(((a + 1) / 2, (b + 1) / 2))
        indices += [base, base + 1, base + 2, base, base + 2, base + 3]
    return positions, normals, uvs, indices


def main():
    output = sys.argv[1] if len(sys.argv) > 1 else "samples"
    os.makedirs(output, exist_ok=True)

    write_gltf(os.path.join(output, "clean_cube.gltf"), *cube())

    positions, normals, uvs, indices = cube()
    normals = [tuple(-x for x in n) if i < 4 else n for i, n in enumerate(normals)]
    write_gltf(os.path.join(output, "inverted_cube.gltf"), positions, normals, uvs, indices)

    positions, normals, uvs, indices = cube()
    positions.append((positions[0][0], positions[0][1], positions[0][2] + 1e-6))
    normals.append(normals[0])
    uvs.append(uvs[0])
    indices[0] = len(positions) - 1
    indices += [1, 2, 2]
    write_gltf(os.path.join(output, "broken_cube.gltf"), positions, normals, uvs, indices)


if __name__ == "__main__":
    main()
