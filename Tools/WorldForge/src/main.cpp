#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct Vertex {
    float x, y, z;
};

struct Region {
    std::string name;
    std::string type;
    float x, z, radius;
};

class WorldForge {
private:
    static constexpr float WORLD_SIZE = 4000.0f;
    static constexpr int RESOLUTION = 256;

    std::mt19937 rng;
    std::vector<Vertex> vertices;
    std::vector<Region> regions;

    float random(float min, float max) {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(rng);
    }

    float terrainHeight(float x, float z) {
        float hills =
            std::sin(x * 0.0025f) * 12.0f +
            std::cos(z * 0.002f) * 15.0f +
            std::sin((x + z) * 0.0015f) * 8.0f;

        float mountain =
            std::max(0.0f,
                std::sin(x * 0.0008f + z * 0.0012f)
            ) * 65.0f;

        return hills + mountain;
    }

    void loadRegions() {
        regions = {
            {"Royal Capital", "capital", 2000, 2000, 500},
            {"Village", "village", 800, 2000, 300},
            {"Wildlands", "forest", 2000, 800, 650},
            {"Forgotten Ruins", "ruins", 3200, 2000, 350},
            {"Frontier", "frontier", 2000, 3300, 400}
        };
    }

    void generateTerrain() {
        std::cout << "[WorldForge] Generating terrain...\n";

        vertices.clear();

        for (int z = 0; z <= RESOLUTION; ++z) {
            for (int x = 0; x <= RESOLUTION; ++x) {
                float worldX = (float)x / RESOLUTION * WORLD_SIZE;
                float worldZ = (float)z / RESOLUTION * WORLD_SIZE;

                vertices.push_back({
                    worldX,
                    terrainHeight(worldX, worldZ),
                    worldZ
                });
            }
        }
    }

    void exportTerrain() {
        std::ofstream file(
            "GeneratedWorld/geometry/terrain.obj"
        );

        if (!file) {
            throw std::runtime_error("Could not create terrain.obj");
        }

        file << std::fixed << std::setprecision(3);

        for (const auto& v : vertices) {
            file << "v " << v.x << " "
                 << v.y << " " << v.z << "\n";
        }

        for (int z = 0; z < RESOLUTION; ++z) {
            for (int x = 0; x < RESOLUTION; ++x) {
                int a = z * (RESOLUTION + 1) + x + 1;
                int b = a + 1;
                int c = a + RESOLUTION + 1;
                int d = c + 1;

                file << "f " << a << " " << c << " " << b << "\n";
                file << "f " << b << " " << c << " " << d << "\n";
            }
        }

        std::cout << "[WorldForge] Terrain exported.\n";
    }

    void exportRoads() {
        std::ofstream file(
            "GeneratedWorld/geometry/roads.obj"
        );

        if (!file) {
            throw std::runtime_error("Could not create roads.obj");
        }

        file << std::fixed << std::setprecision(3);

        // A connected road network between the five regions.
        std::vector<std::pair<float, float>> path = {
            {800, 2000},
            {1400, 2000},
            {2000, 2000},
            {2600, 2000},
            {3200, 2000},
            {2000, 800},
            {2000, 1400},
            {2000, 2600},
            {2000, 3300}
        };

        int index = 1;

        for (const auto& p : path) {
            float x = p.first;
            float z = p.second;
            float y = terrainHeight(x, z) + 1.0f;
            float halfWidth = 7.0f;

            file << "v " << x - halfWidth << " " << y << " " << z << "\n";
            file << "v " << x + halfWidth << " " << y << " " << z << "\n";

            if (index > 1) {
                int a = index - 2;
                int b = index - 1;

                file << "f " << a + 1 << " " << a + 2
                     << " " << b + 1 << "\n";

                file << "f " << a + 2 << " " << b + 2
                     << " " << b + 1 << "\n";
            }

            index += 2;
        }

        std::cout << "[WorldForge] Road geometry exported.\n";
    }

    void exportPlacements() {
        std::ofstream file(
            "GeneratedWorld/environment/object_placements.json"
        );

        if (!file) {
            throw std::runtime_error("Could not create object placements");
        }

        file << "{\n  \"objects\": [\n";

        bool first = true;

        auto place = [&](const std::string& type, float x, float z) {
            if (!first) file << ",\n";
            first = false;

            file << "    {\"type\":\"" << type
                 << "\",\"x\":" << x
                 << ",\"y\":" << terrainHeight(x, z)
                 << ",\"z\":" << z << "}";
        };

        // Forest trees, avoiding the central capital.
        for (int i = 0; i < 500; ++i) {
            float x = random(0, WORLD_SIZE);
            float z = random(0, WORLD_SIZE);

            float distanceToCapital = std::hypot(
                x - 2000.0f, z - 2000.0f
            );

            if (distanceToCapital > 650 &&
                distanceToCapital < 1700) {
                place("tree", x, z);
            }
        }

        // Rocks across the landscape.
        for (int i = 0; i < 150; ++i) {
            float x = random(0, WORLD_SIZE);
            float z = random(0, WORLD_SIZE);
            place("rock", x, z);
        }

        // Village buildings.
        for (int i = 0; i < 14; ++i) {
            float angle = (float)i * 6.2831853f / 14.0f;
            float x = 800 + std::cos(angle) * 110;
            float z = 2000 + std::sin(angle) * 110;
            place("village_house", x, z);
        }

        // Capital landmarks.
        place("royal_palace", 2000, 2000);
        place("castle_wall", 2000, 1500);
        place("market", 2200, 2150);
        place("noble_estate", 1750, 2150);

        // Ruins.
        place("ancient_tower", 3200, 2000);
        place("ruined_wall", 3300, 2100);
        place("dungeon_entrance", 3100, 1850);

        // Frontier.
        place("frontier_fortress", 2000, 3300);
        place("watchtower", 1850, 3250);
        place("watchtower", 2150, 3250);

        file << "\n  ]\n}\n";

        std::cout << "[WorldForge] Object placements exported.\n";
    }

    void exportManifest() {
        std::ofstream file(
            "GeneratedWorld/world_manifest.json"
        );

        if (!file) {
            throw std::runtime_error("Could not create manifest");
        }

        file << "{\n"
             << "  \"name\": \"GAMBIT Original Kingdom\",\n"
             << "  \"generator\": \"GAMBIT WorldForge\",\n"
             << "  \"version\": 1,\n"
             << "  \"world_width\": " << WORLD_SIZE << ",\n"
             << "  \"world_depth\": " << WORLD_SIZE << ",\n"
             << "  \"terrain_resolution\": " << RESOLUTION << ",\n"
             << "  \"regions\": [\n";

        for (size_t i = 0; i < regions.size(); ++i) {
            const auto& r = regions[i];

            file << "    {\"name\":\"" << r.name
                 << "\",\"type\":\"" << r.type
                 << "\",\"x\":" << r.x
                 << ",\"z\":" << r.z
                 << ",\"radius\":" << r.radius << "}";

            if (i + 1 < regions.size()) file << ",";
            file << "\n";
        }

        file << "  ]\n}\n";

        std::cout << "[WorldForge] World manifest exported.\n";
    }

public:
    explicit WorldForge(unsigned int seed) : rng(seed) {}

    void generate() {
        fs::create_directories("GeneratedWorld/geometry");
        fs::create_directories("GeneratedWorld/environment");
        fs::create_directories("GeneratedWorld/gameplay");
        fs::create_directories("GeneratedWorld/preview");
        fs::create_directories("GeneratedWorld/terrain");

        loadRegions();
        generateTerrain();
        exportTerrain();
        exportRoads();
        exportPlacements();
        exportManifest();

        std::cout << "\n====================================\n";
        std::cout << " GAMBIT WORLDFORGE COMPLETE\n";
        std::cout << "====================================\n";
        std::cout << "World: 4000 x 4000 units\n";
        std::cout << "Terrain: 256 x 256 grid\n";
        std::cout << "Regions: " << regions.size() << "\n";
        std::cout << "Output: GeneratedWorld/\n";
    }
};

int main() {
    try {
        WorldForge generator(20261225);
        generator.generate();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "[WorldForge ERROR] " << e.what() << "\n";
        return 1;
    }
}
