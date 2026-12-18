#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Vertex {
    float x, y, z;
    float r, g, b;
};

struct Vec3 {
    float x, y, z;
};

static bool writeGmesh(
    const std::string& output,
    const std::vector<Vertex>& vertices
) {
    if (vertices.empty()) return false;

    float bounds[6] = {
        vertices[0].x, vertices[0].y, vertices[0].z,
        vertices[0].x, vertices[0].y, vertices[0].z
    };

    for (const auto& v : vertices) {
        bounds[0] = std::min(bounds[0], v.x);
        bounds[1] = std::min(bounds[1], v.y);
        bounds[2] = std::min(bounds[2], v.z);
        bounds[3] = std::max(bounds[3], v.x);
        bounds[4] = std::max(bounds[4], v.y);
        bounds[5] = std::max(bounds[5], v.z);
    }

    std::ofstream file(output, std::ios::binary);
    if (!file) return false;

    const char magic[4] = {'G', 'M', 'B', 'T'};
    const std::uint32_t version = 1;
    const std::uint32_t count =
        static_cast<std::uint32_t>(vertices.size());

    file.write(magic, 4);
    file.write(reinterpret_cast<const char*>(&version), 4);
    file.write(reinterpret_cast<const char*>(&count), 4);
    file.write(reinterpret_cast<const char*>(bounds), sizeof(bounds));
    file.write(
        reinterpret_cast<const char*>(vertices.data()),
        static_cast<std::streamsize>(
            vertices.size() * sizeof(Vertex)
        )
    );

    return file.good();
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr
            << "Usage: obj_to_gmesh input.obj output.gmesh\n";
        return 1;
    }

    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "Cannot open OBJ: " << argv[1] << '\n';
        return 1;
    }

    std::vector<Vec3> positions;
    std::vector<Vertex> vertices;
    std::string line;

    while (std::getline(input, line)) {
        std::istringstream stream(line);
        std::string type;
        stream >> type;

        if (type == "v") {
            Vec3 p{};
            if (stream >> p.x >> p.y >> p.z) {
                positions.push_back(p);
            }
        }
        else if (type == "f") {
            std::vector<int> face;
            std::string token;

            while (stream >> token) {
                const auto slash = token.find('/');
                const std::string indexText =
                    token.substr(0, slash);

                if (indexText.empty()) continue;

                int index = 0;
                try {
                    index = std::stoi(indexText);
                } catch (...) {
                    face.clear();
                    break;
                }

                if (index < 0) {
                    index = static_cast<int>(positions.size()) + index;
                } else {
                    index -= 1;
                }

                if (index < 0 ||
                    index >= static_cast<int>(positions.size())) {
                    face.clear();
                    break;
                }

                face.push_back(index);
            }

            // Triangulate polygon faces using a triangle fan.
            for (std::size_t i = 1; i + 1 < face.size(); ++i) {
                const int indices[] = {
                    face[0], face[i], face[i + 1]
                };

                for (int index : indices) {
                    const Vec3& p = positions[index];

                    // Natural terrain colour variation.
                    const float variation =
                        std::clamp(0.48f + p.y * 0.015f, 0.0f, 1.0f);

                    vertices.push_back({
                        p.x, p.y, p.z,
                        0.16f + variation * 0.12f,
                        0.30f + variation * 0.22f,
                        0.12f + variation * 0.08f
                    });
                }
            }
        }
    }

    if (positions.empty() || vertices.empty()) {
        std::cerr << "OBJ contains no usable triangle geometry.\n";
        return 1;
    }

    if (!writeGmesh(argv[2], vertices)) {
        std::cerr << "Failed to write GMBT model.\n";
        return 1;
    }

    std::cout << "Converted OBJ to GAMBIT GMBT\n"
              << "Source vertices: " << positions.size() << '\n'
              << "Triangle vertices: " << vertices.size() << '\n'
              << "Output: " << argv[2] << '\n';

    return 0;
}
