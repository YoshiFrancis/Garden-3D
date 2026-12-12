#ifndef GRAPHICS_DRAW_HPP
#define GRAPHICS_DRAW_HPP

#include <vector>
#include "garden.hpp"
#include "garden_utils.hpp"

/*
 * Provide the ability to draw a cube in some space with a specific color.
 *
 * A complicated drawing mechanism is not needed as flowers and terrain are discrete
 * and simply can call the functions to draw itself one-by-one using cubes.
 *
 * Interface: 
 * 1. draw_data(const std::vector<{glm::vec3 pos, glm::vec3 color});
 * 2. clear_world();
 *
 */

namespace garden_3d {

void draw_data(const std::vector<FlowerData>& data);
void draw_data(const GardenData& data);
void draw_floor(const Floor& floor);
void clear_world();

};

#endif
