#include "flower.hpp"
#include "garden.hpp"
#include "garden_utils.hpp"
#include "glm/fwd.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <climits>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <tuple>
#include <vector>

using namespace garden_3d;


namespace {

constexpr unsigned int DEFAULT_FLOWER_ID = 1000;

enum class STEM {
    UP=0,
    DIAG_UP=1,
    NEWCHAR_AND_DARKEN=2,
    NEW_STEM=3
};

enum class PETAL {
    FORWARD_MAYBE_INC_WIDTH=0,
    COLOR_AND_CHAR=1,
    VERT_AND_CHAR=2,
    NOTHING=3
};

std::vector<int> parse(unsigned int randomId) {
    const auto get_bit_pair = [randomId](int idx) {
        return (randomId >> idx) & 3u;
    };

    std::vector<int> bits;

    for (int idx = 0; idx < 32 - 1; ++idx) {
        bits.push_back(get_bit_pair(idx));
    }

    return bits;
}

std::tuple<FlowerData, std::vector<glm::vec3> > generateStemData(std::vector<STEM> stem_chars, std::mt19937& gen) {
    const int MAX_STEM_BLOCKS = 20;
    FlowerData stem_data;
    // initial color is green
    glm::vec3 color = glm::vec3(0, 128, 0);
    // initial position is in the center of the tile
    glm::vec3 pos = glm::vec3(TILE_SIZE/2, 0, TILE_SIZE/2);

    std::uniform_int_distribution<int> distrib(0, 3);
    std::uniform_int_distribution<int> tile_distrib(2, 13);


    std::array<glm::vec3, 4> diag_dirs = {
        glm::vec3(1,0,0), glm::vec3(-1,0,0),
        glm::vec3(0,0,1), glm::vec3(0,0,-1)
    };

    std::array<STEM, 4> characters_to_choose = {
        STEM::DIAG_UP, STEM::NEW_STEM, STEM::UP,
        STEM::NEWCHAR_AND_DARKEN
    };

    std::set<std::pair<int, int>> roots = {{int(pos.x), int(pos.z)}};
    std::vector<glm::vec3> tops = {};

    while (stem_data.positions.size() < MAX_STEM_BLOCKS && !stem_chars.empty()) {
        STEM next_char = stem_chars.back();
        stem_chars.pop_back();

        stem_data.colors.push_back(color);
        stem_data.positions.push_back(pos);

        int random_number = distrib(gen);
        int x = tile_distrib(gen);
        int z = tile_distrib(gen);
        glm::vec3 new_pos = glm::vec3(x, 0, z);
        while (roots.count({x, z})) {
            x = tile_distrib(gen);
            z = tile_distrib(gen);
            new_pos = glm::vec3(x, 0, z);
        }

        switch (next_char) {
            case STEM::UP:
                if (pos.y >= 10) {
                    stem_chars.push_back(STEM::NEW_STEM);
                }
                else
                    pos.y += 1;
                break;

            case STEM::DIAG_UP:
                if (pos.y >= 10) {
                    stem_chars.push_back(STEM::NEW_STEM);
                }
                else {
                    const glm::vec3 next = pos + diag_dirs[random_number];
                    if (next.x >= 0 && next.x < TILE_SIZE &&
                        next.z >= 0 && next.z < TILE_SIZE) {
                        pos += diag_dirs[random_number];
                    }
                    ++pos.y;
                }
                break;

            case STEM::NEWCHAR_AND_DARKEN:
                stem_chars.insert(stem_chars.begin(), characters_to_choose[random_number]);
                color = glm::clamp(color + glm::vec3(10, -5, 10), 0.0f, 255.0f);
                stem_data.colors.pop_back();
                stem_data.positions.pop_back();
                break;

            case STEM::NEW_STEM:
                tops.push_back(pos);
                roots.emplace(x, z);
                pos = new_pos;
                break;
        }
    }

    if (pos.y != 0) {
        tops.push_back(stem_data.positions.back());
    }

    return {stem_data, tops};
}

bool fitsPetalTile(const glm::vec3& pos) {
    return pos.x >= 0 && pos.x < TILE_SIZE && pos.y >= 0 && pos.y < TILE_SIZE &&
           pos.z >= 0 && pos.z < TILE_SIZE;
}

FlowerData generatePetalData(const std::vector<PETAL>& petal_chars,
                            const std::vector<glm::vec3>& stem_tops,
                            const FlowerData& stem_data, std::mt19937& gen) {
    const int MAX_PETAL_BLOCKS = 80;
    const std::array<int, 3> commands_per_stem{10, 5, 4};

    std::array<std::vector<PETAL>, commands_per_stem.size()> stem_commands;

    const auto stem_count = std::min(stem_tops.size(), stem_commands.size());
    auto end = petal_chars.end();

    for (int stem = 0; stem < stem_count; ++stem) {
        const auto remaining = static_cast<int>(end - petal_chars.begin());
        const auto count = std::min(commands_per_stem[stem], remaining);
        const auto first = end - count;
        stem_commands[stem].assign(first, end);
        end = first;
    }
    if (stem_count > 0 && end != petal_chars.begin()) {
        stem_commands[stem_count - 1].insert(
            stem_commands[stem_count - 1].begin(), petal_chars.begin(), end);
        end = petal_chars.begin();
    }

    const std::array<glm::vec3, 4> directions = {
        glm::vec3(0,0,1), glm::vec3(1,0,0),
        glm::vec3(0,0,-1), glm::vec3(-1,0,0)
    };

    std::uniform_int_distribution<int> distrib(0, 3);
    std::uniform_int_distribution<int> default_color(0, 255);
    std::bernoulli_distribution coin_flip(0.5);
    std::uniform_int_distribution<int> color_delta(-30, 30);
    FlowerData petal_data;

    // tuple because they can be ordered without doing weird stuff
    std::set<std::tuple<int, int, int>> occupied;

    for (const glm::vec3& pos : stem_data.positions) {
        occupied.emplace(pos.x, pos.y, pos.z);
    }

    auto commands_remaining = static_cast<std::size_t>(petal_chars.end() - end);
    for (std::size_t stem = 0; stem < stem_count && !stem_commands[stem].empty(); ++stem) {
        auto& commands = stem_commands[stem];

        int blocks_used = petal_data.positions.size();
        int block_limit = blocks_used +
            (MAX_PETAL_BLOCKS - blocks_used) * commands.size() / commands_remaining;
        commands_remaining -= commands.size();

        const glm::vec3 top = stem_tops[stem] + glm::vec3(0, 1, 0);
        const float max_radius = std::max({top.x, top.z, TILE_SIZE - 1 - top.x, TILE_SIZE - 1 - top.z});
        glm::vec3 pos(0);
        glm::vec3 color(default_color(gen), default_color(gen), default_color(gen));
        int half_width = 0;

        // Build one side relative to the stem, growing along the local Z axis.
        FlowerData side;
        const auto addSideBlock = [&](const glm::vec3& offset) {
            side.positions.push_back(offset);
            side.colors.push_back(color);
        };

        // Color and vertical commands can keep adding commands without placing a cube.
        for (int commands_left = 2 * commands.size();
             commands_left > 0 && !commands.empty();
             --commands_left) {
            const PETAL next_char = commands.back();
            commands.pop_back();

            switch (next_char) {
                case PETAL::FORWARD_MAYBE_INC_WIDTH:
                    if (pos.z < max_radius) {
                        ++pos.z;
                        if (coin_flip(gen)) ++half_width;
                        addSideBlock(pos);
                        for (int offset = 1; offset <= half_width; ++offset) {
                            const glm::vec3 sideways(offset, 0, 0);
                            addSideBlock(pos - sideways);
                            addSideBlock(pos + sideways);
                        }
                    }
                    break;

                case PETAL::COLOR_AND_CHAR: {
                    const float red = color_delta(gen);
                    const float green = color_delta(gen);
                    const float blue = color_delta(gen);
                    color = glm::clamp(color + glm::vec3(red, green, blue), 0.0f, 255.0f);
                    commands.insert(commands.begin(), static_cast<PETAL>(distrib(gen)));
                    break;
                }

                case PETAL::VERT_AND_CHAR: {
                    const glm::vec3 step(0, coin_flip(gen) ? 1 : -1, 0);
                    if (fitsPetalTile(top + glm::vec3(0, pos.y, 0) + step)) {
                        pos += step;
                        addSideBlock(pos);
                    }
                    commands.insert(commands.begin(), static_cast<PETAL>(distrib(gen)));
                    break;
                }

                case PETAL::NOTHING:
                    break;
            }
        }

        // Attach the petals to the stem even when the first command moves away from the base.
        if (!side.positions.empty() &&
            std::find(side.positions.begin(), side.positions.end(), glm::vec3(0)) == side.positions.end()) {
            const glm::vec3 base_color = side.colors.front();
            side.positions.insert(side.positions.begin(), glm::vec3(0));
            side.colors.insert(side.colors.begin(), base_color);
        }

        // Rotate the generated side around the stem and keep matching positions and colors.
        // This produces the feeling of radial symmetry!!!!
        for (int block = 0; block < side.positions.size(); ++block) {
            const auto& offset = side.positions[block];
            const int copies = offset.z == 0 ? 1 : directions.size();

            // i can actually go over the limit of 80 blocks while placing the rotation.
            // but i placed the 80 limit so the flowers wouldnt look too big. 
            // they look small enough!

            for (int dir = 0; dir < copies; ++dir) {
                const auto& forward = directions[dir];
                const glm::vec3 sideways(forward.z, 0, -forward.x);
                const glm::vec3 world_pos = top + offset.x * sideways +
                    glm::vec3(0, offset.y, 0) + offset.z * forward;

                if (fitsPetalTile(world_pos) && occupied.emplace(world_pos.x, world_pos.y, world_pos.z).second) {
                    petal_data.positions.push_back(world_pos);
                    petal_data.colors.push_back(side.colors[block]);
                }
            }
        }
    }

    return petal_data;
}


};

Flower::Flower(int seed, const std::string& default_flower) : _seed(seed), _gen(seed) {
    if (default_flower.empty() || !loadData(default_flower)) {
        generate("grass");
    }
}

bool Flower::generate(std::string_view text) {

    if (text.empty()) {
        std::uniform_int_distribution<int> dist(0, INT_MAX);

        return generate(dist(_gen));
    }
    unsigned int id;
    const auto end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, id);
    if (parsed.ec == std::errc{} && parsed.ptr == end) return generate(id);

    // https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
    // hash function to turn string into integer
    std::uint32_t hash = 2166136261u;
    for (unsigned char character : text) {
        hash = (hash ^ character) * 16777619u;
    }
    return generate(hash);
}

bool Flower::generate(unsigned int randomId) {
    std::vector<int> bit_pairs = parse(randomId);

    std::vector<STEM> stem_chars;
    std::vector<PETAL> petal_chars;

    for (int idx = 0; idx < STEM_BITS; ++idx) {
        stem_chars.push_back(static_cast<STEM>(bit_pairs[idx]));
    }

    for (int idx = STEM_BITS; idx < bit_pairs.size(); ++idx) {
        petal_chars.push_back(static_cast<PETAL>(bit_pairs[idx]));
    }

    auto [stem_data, stem_tops] = generateStemData(stem_chars, _gen);
    FlowerData petal_data = generatePetalData(petal_chars, stem_tops, stem_data, _gen);

    stem_data.colors.insert(stem_data.colors.end(), petal_data.colors.begin(), petal_data.colors.end());
    stem_data.positions.insert(stem_data.positions.end(), petal_data.positions.begin(), petal_data.positions.end());

    if (!valid_flower_data(stem_data)) {
        return false;
    }

    stem_data.generation_id = randomId;
    _data = std::move(stem_data);
    return true;
}

bool Flower::loadData(const std::string& filename) {
    const auto candidate = parse_flower_file(filename);
    if (!candidate.has_value()) return false;
    _data = candidate.value();
    return true;
}

FlowerData Flower::getData() const { return _data; }
void Flower::clear() { _data = {}; }
void Flower::changeSeed(int seed) { _seed = seed; }

bool Flower::saveData(const std::string& file_path) {
    if (!valid_flower_data(_data)) return false;
    const std::filesystem::path path(file_path);
    std::ofstream file(path);
    if (!file) return false;

    const std::string name = path.stem().string();
    file << name << '\n' << FLOWER_GENERATION_ID_PREFIX;

    if (_data.generation_id.has_value()) {
        file << _data.generation_id.value();
    } else {
        file << "unknown";
    }

    file << '\n';
    for (std::size_t i = 0; i < _data.positions.size(); ++i) {
        const auto& p = _data.positions[i];
        const auto& c = _data.colors[i];
        file << p.x << ',' << p.y << ',' << p.z << '|'
             << c.r << ',' << c.g << ',' << c.b << '\n';
    }

    file.close();
    if (!file) return false;
    _data.name = name;

    return true;
}
