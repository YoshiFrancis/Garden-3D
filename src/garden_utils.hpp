#ifndef GARDEN_UTILS_HPP
#define GARDEN_UTILS_HPP

#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace garden_3d {

static const std::string FLOWER_DIR = "flowers/";
inline constexpr std::string_view FLOWER_GENERATION_ID_PREFIX = "# Flower ID: ";

using flower_id = int;

/* the actual flower */
struct FlowerData {
  std::string name;
  std::vector<glm::vec3> positions;
  std::vector<glm::vec3> colors;
  std::optional<unsigned int> generation_id = std::nullopt;
};


/* these are all the flowers of the garden */
struct GardenData {
  std::vector<glm::vec3> positions;
  std::vector<glm::vec3> colors;
};

inline std::unordered_map<flower_id, FlowerData> flowers_map;
/* all ids of flowers will be from [0, flower_id)*/
inline flower_id next_id = 0;

// Flower files start with a name and a generation ID comment, followed by x,y,z|r,g,b rows.
std::optional<FlowerData> parse_flower_file(const std::string &filename);
// Reject malformed cube data; registration also enforces the 16x16 footprint.
bool valid_flower_data(const FlowerData& data);
flower_id register_flower(FlowerData data);

} // namespace garden_3d

#endif
