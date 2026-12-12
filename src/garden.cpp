#include "garden.hpp"

#include <algorithm>
#include <array>
#include <random>
#include <stdexcept>

using namespace garden_3d;

namespace {

constexpr glm::vec3 DEFAULT_FLOOR_COLOR(0.25f, 0.49f, 0.27f);
constexpr std::array<glm::vec3, 6> GREEN_CLUSTER_COLORS{{
    DEFAULT_FLOOR_COLOR, {0.39f, 0.57f, 0.26f}, {0.24f, 0.53f, 0.40f},
    {0.45f, 0.61f, 0.35f}, {0.29f, 0.43f, 0.21f}, {0.30f, 0.59f, 0.29f}
}};
constexpr std::array<glm::vec3, 6> CLUSTER_COLORS{{
    {0.70f, 0.57f, 0.36f}, {0.57f, 0.47f, 0.64f}, {0.37f, 0.57f, 0.65f},
    {0.69f, 0.44f, 0.34f}, {0.62f, 0.67f, 0.37f}, {0.63f, 0.46f, 0.53f}
}};

} // namespace

Garden::Garden(int seed, const std::string& default_garden)
    : _seed(seed), noise(seed) {
    noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    noise.SetFrequency(0.08f); // Sample in tile coordinates, independent of block size.
    generateGarden();
}

void Garden::changeCluster(flower_id to_flower, int cluster_idx) {
    if (flowers_map.find(to_flower) == flowers_map.end())
        throw std::invalid_argument("Unknown flower ID");
    if (cluster_idx < 0 || cluster_idx >= int(_clusters.size()))
        throw std::out_of_range("Unknown cluster index");
    _clusters[cluster_idx].id = to_flower;
}

std::optional<int> Garden::clusterIndexAt(float world_x, float world_z) const {
    if (!(world_x >= 0.0f && world_x < GARDEN_WORLD_WIDTH &&
          world_z >= 0.0f && world_z < GARDEN_WORLD_LENGTH)) {
        return std::nullopt;
    }

    const glm::vec2 tile(static_cast<int>(world_x / TILE_SIZE), static_cast<int>(world_z / TILE_SIZE));
    for (std::size_t index = 0; index < _clusters.size(); ++index) {
        const auto& tiles = _clusters[index].grid_pos;
        if (std::find(tiles.begin(), tiles.end(), tile) != tiles.end()) return static_cast<int>(index);
    }
    return std::nullopt;
}

void Garden::changeSeed(int seed) {
    _seed = seed;
    noise.SetSeed(seed);
}

GardenData Garden::getData() {
    GardenData data;
    for (const Cluster& cluster : _clusters) {
        const auto found = flowers_map.find(cluster.id);
        if (found == flowers_map.end()) continue;
        const FlowerData& flower = found->second;
        if (!valid_flower_data(flower)) continue;
        glm::vec3 minimum = flower.positions.front();
        glm::vec3 maximum = minimum;
        for (const auto& p : flower.positions) {
            minimum = glm::min(minimum, p);
            maximum = glm::max(maximum, p);
        }
        const glm::vec3 extent = maximum - minimum + glm::vec3(1.0f);
        for (const glm::vec2& tile : cluster.grid_pos) {
            // Center the footprint in its tile and rest the lowest cubes on the floor.
            const glm::vec3 origin(tile.x * TILE_SIZE + (TILE_SIZE - extent.x) * 0.5f,
                                   0.0f,
                                   tile.y * TILE_SIZE + (TILE_SIZE - extent.z) * 0.5f);
            for (std::size_t i = 0; i < flower.positions.size(); ++i) {
                data.positions.push_back(origin + flower.positions[i] - minimum);
                data.colors.push_back(flower.colors[i]);
            }
        }
    }
    return data;
}

Floor Garden::getFloor() { return _floor; }

void Garden::generateGarden() {
    _floor = Floor();
    _clusters.clear();
    const int tile_count = GARDEN_WIDTH * GARDEN_LENGTH;
    _floor.grid_pos.reserve(tile_count);
    _floor.grid_colors.assign(tile_count, DEFAULT_FLOOR_COLOR);
    std::vector<int> bands;
    bands.reserve(tile_count);

    for (int z = 0; z < GARDEN_LENGTH; ++z) {
        for (int x = 0; x < GARDEN_WIDTH; ++x) {
            const float sample = noise.GetNoise(float(x), float(z));
            _floor.grid_pos.emplace_back(x, z);
            bands.push_back(std::clamp(int((sample + 1.0f) * 2.0f), 0, 3));
        }
    }

    std::vector<flower_id> ids;
    for (const auto& entry : flowers_map) 
        ids.push_back(entry.first);

    std::sort(ids.begin(), ids.end());
    std::mt19937 random(static_cast<unsigned int>(_seed));
    std::vector<bool> visited(tile_count, false);

    std::uniform_int_distribution<std::size_t>distr(0, ids.size() - 1);
    

    for (int start = 0; start < tile_count; ++start) {
        if (visited[start]) continue;
        Cluster cluster;
        cluster.id = ids.empty() ? -1 : ids[distr(random)];
        int band = bands[start];

        auto& palette = CLUSTER_COLORS;
        float brightness = band % 2 == 0 ? 0.8f : 1.0f;

        auto cluster_color = ids.empty() ? DEFAULT_FLOOR_COLOR
            : palette[_clusters.size() % palette.size()] * brightness;
            
        std::vector<int> pending{start};
        visited[start] = true;
        for (std::size_t cursor = 0; cursor < pending.size(); ++cursor) {
            int index = pending[cursor];
            int x = index % GARDEN_WIDTH;
            int z = index / GARDEN_WIDTH;
            cluster.grid_pos.emplace_back(x, z);
            _floor.grid_colors[index] = cluster_color;
            for (const glm::vec2 step : {glm::vec2(-1, 0), glm::vec2(1, 0),
                                         glm::vec2(0, -1), glm::vec2(0, 1)}) {
                int next_x = x + step.x;
                int next_z = z + step.y;
                if (next_x < 0 || next_x >= GARDEN_WIDTH || next_z < 0 || next_z >= GARDEN_LENGTH) continue;
                const int neighbor = next_z * GARDEN_WIDTH + next_x;
                if (!visited[neighbor] && bands[neighbor] == band) {
                    visited[neighbor] = true;
                    pending.push_back(neighbor);
                }
            }
        }
        _clusters.push_back(std::move(cluster));
    }
}