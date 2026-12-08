#ifndef GARDEN_UTILS_HPP
#define GARDEN_UTILS_HPP

#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace garden_3d {

static const std::string FLOWER_DIR = "flowers/";

using flower_id = int;

/* the actual flower */
struct FlowerData {
  std::string name;
  std::vector<glm::vec3> positions;
  std::vector<glm::vec3> colors;
};


/* these are all the flowers of the garden */
struct GardenData {
  std::vector<glm::vec3> positions;
  std::vector<glm::vec3> colors;
};

extern std::unordered_map<flower_id, FlowerData> flowers_map;
/* all ids of flowers will be from [0, flower_id)*/
inline flower_id next_id = 0;

/*
 *
 *  The structure of a line in the file will be x,y,z|r,g,b
 *  Each line describe a sing cube making up the flower.
 *
 */
std::optional<FlowerData> parse_flower_file(const std::string &filename);
void register_flower(FlowerData data);

} // namespace garden_3d

#endif
