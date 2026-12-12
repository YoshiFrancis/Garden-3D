#include "garden_utils.hpp"
#include "garden.hpp"

#include <charconv>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace garden_3d;

// mainly for manually crafted flower files
bool garden_3d::valid_flower_data(const FlowerData& data) {
    if (data.positions.empty() || data.positions.size() != data.colors.size()) return false;
    glm::vec3 minimum = data.positions.front();
    glm::vec3 maximum = minimum;
    for (std::size_t i = 0; i < data.positions.size(); ++i) {
        for (int rgb = 0; rgb < 3; ++rgb) {
            if (data.colors[i][rgb] < 0 || data.colors[i][rgb] > 255) 
                return false;
        }
        minimum = glm::min(minimum, data.positions[i]);
        maximum = glm::max(maximum, data.positions[i]);
    }
    
    return maximum.x - minimum.x + 1 <= TILE_SIZE &&
           maximum.z - minimum.z + 1 <= TILE_SIZE;
}

std::optional<FlowerData> garden_3d::parse_flower_file(const std::string& filename) {
    std::ifstream file(std::filesystem::path(FLOWER_DIR) / filename);
    FlowerData data;
    std::string line;
    if (!std::getline(file, data.name) || !std::getline(file, line) ||
        data.name.find_first_not_of(" \t\r") == std::string::npos ||
        line.compare(0, FLOWER_GENERATION_ID_PREFIX.size(), FLOWER_GENERATION_ID_PREFIX) != 0) {
        return std::nullopt;
    }
    if (data.name.back() == '\r') data.name.pop_back();
    if (line.back() == '\r') line.pop_back();

    unsigned int id;
    const char* end = line.data() + line.size();
    const auto result = std::from_chars(line.data() + FLOWER_GENERATION_ID_PREFIX.size(), end, id);
    if (result.ec == std::errc{} && result.ptr == end) data.generation_id = id;

    while (std::getline(file, line)) {
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        glm::vec3 position, color;
        char comma1, comma2, bar, comma3, comma4;
        std::istringstream input(line);
        if (!(input >> position.x >> comma1 >> position.y >> comma2 >> position.z
                    >> bar >> color.r >> comma3 >> color.g >> comma4 >> color.b) ||
            comma1 != ',' || comma2 != ',' || bar != '|' ||
            comma3 != ',' || comma4 != ',') return std::nullopt;
        input >> std::ws;
        if (!input.eof()) return std::nullopt;
        data.positions.push_back(position);
        data.colors.push_back(color);
    }
    if (file.bad() || !valid_flower_data(data)) return std::nullopt;
    return data;
}

flower_id garden_3d::register_flower(FlowerData data) {
    if (!valid_flower_data(data)) {
        throw std::invalid_argument("Flower data is invalid in register_flower");
    }

    for (auto& entry : flowers_map) {
        if (entry.second.name == data.name) {
            entry.second = std::move(data);
            return entry.first;
        }
    }
    const flower_id id = next_id++;
    flowers_map.emplace(id, std::move(data));
    return id;
}
