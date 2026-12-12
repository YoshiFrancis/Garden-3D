#ifndef GRAPHICS_GARDEN_HPP
#define GRAPHICS_GARDEN_HPP

#include <optional>
#include <tuple>
#include <vector>
#include "garden_utils.hpp"
#include "glm/fwd.hpp"
#include "FastNoiseLite.h"

/*
 * Flower will hold information on itself and how to draw itself by referencing a file.
 *
 * The flower class will hold information on the L-System used to generate it. The flower 
 * class will also hold the UI needed to collect the L-System and generate the flower from such.
 *
 * Interface:
 * 1. generate(std::vector<std::string> flowers, int seed);
 * 2. draw();
 * 3. clear();
 *
 */

namespace garden_3d {

inline constexpr int GARDEN_WIDTH = 40;
inline constexpr int GARDEN_LENGTH = 60;
// Grid dimensions count flowers; each flower gets a 16-by-16 block footprint.
inline constexpr float TILE_SIZE = 16.0f;
inline constexpr float GARDEN_WORLD_WIDTH = GARDEN_WIDTH * TILE_SIZE;
inline constexpr float GARDEN_WORLD_LENGTH = GARDEN_LENGTH * TILE_SIZE;

struct Cluster {
    std::vector<glm::vec2> grid_pos;
    flower_id id;
};

struct Floor {
    std::vector<glm::vec2> grid_pos;
    std::vector<glm::vec3> grid_colors;
};

class Garden {
private:
    std::vector<Cluster> _clusters;
    Floor _floor;
    int _seed;
    FastNoiseLite noise;

public:
    Garden(int seed, const std::string& default_garden); // will draw() on initialization the default_garden

    void changeCluster(flower_id to_flower, int cluster_idx);
    std::optional<int> clusterIndexAt(float world_x, float world_z) const;
    void changeSeed(int seed);
    
    GardenData getData();
    Floor getFloor();
    const std::vector<Cluster>& getClusters() const { return _clusters; }
    int getSeed() const { return _seed; }
    void generateGarden(); // will manipulate _clusters

private:
};

    
};

#endif
