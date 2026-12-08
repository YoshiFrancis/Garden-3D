#ifndef GRAPHICS_GARDEN_HPP
#define GRAPHICS_GARDEN_HPP

#include <tuple>
#include <vector>
#include "flower.hpp"
#include "garden_utils.hpp"
#include "glm/fwd.hpp"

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

struct Cluster {
    std::vector<glm::vec2> grid_pos;
    flower_id id;
};

class Garden {
private:
    std::vector<Cluster> _clusters;
    int _seed;

public:
    Garden(int seed, const std::string& default_garden); // will draw() on initialization the default_garden

    void changeCluster(flower_id to_flower, int cluster_idx);
    void changeSeed(int seed);
    
    GardenData getData();

private:
    void generateGarden(); // will manipulate _clusters
    void saveGarden(const std::string& file_name);
};

    
};

#endif
