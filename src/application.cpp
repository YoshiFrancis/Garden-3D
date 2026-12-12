#include "application.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <utility>

using namespace garden_3d;
namespace fs = std::filesystem;

namespace {
constexpr auto LISTLESS_INTERVAL = std::chrono::milliseconds(500);

void requireEnd(std::istringstream& input) {
    input >> std::ws;
    if (!input.eof()) throw std::invalid_argument("Unexpected extra arguments");
}
std::string flowerFilename(std::istringstream& input) {
    std::string filename;
    if (!(input >> filename)) throw std::invalid_argument("Provide a flower filename");
    requireEnd(input);
    const fs::path path(filename);
    if (path != path.filename() || filename == "." || filename == "..")
        throw std::invalid_argument("Use a filename inside flowers/, without a directory");
    if (path.extension().empty()) filename += ".txt";
    else if (path.extension() != ".txt")
        throw std::invalid_argument("Flower files use the .txt extension");
    return filename;
}
}

Application::Application() : garden(100, ""), flower(100, "") {
    std::vector<fs::path> files;
    if (fs::exists(FLOWER_DIR)) {
        for (const auto& entry : fs::directory_iterator(FLOWER_DIR)) {
            if (entry.is_regular_file() && entry.path().extension() == ".txt")
                files.push_back(entry.path().filename());
        }
    }
    std::sort(files.begin(), files.end());
    for (const auto& file : files) {
        if (auto data = parse_flower_file(file.string())) register_flower(*data);
    }
    refreshFlower();
    refreshGarden();
}

CameraType Application::view() const {
    return listless && active_view != FLOWER_VIEW ? GARDEN_VIEW : active_view;
}
void Application::setView(CameraType view) {
    stopListless();
    active_view = view;
    if (active_view != FLOWER_VIEW) garden_view = active_view;
}
void Application::toggleView() {
    setView(active_view == FLOWER_VIEW ? garden_view : FLOWER_VIEW);
}
void Application::toggleGardenView() {
    if (active_view == FLOWER_VIEW) return;
    setView(active_view == GARDEN_VIEW ? GARDEN_GROUND_VIEW : GARDEN_VIEW);
}
void Application::regenerateRandom() {
    stopListless();
    if (active_view == FLOWER_VIEW) {
        if (flower.generate("")) {
            last_text.clear();
            refreshFlower();
        }
        return;
    }

    std::random_device random;
    std::uniform_int_distribution<int> seeds(0, std::numeric_limits<int>::max());
    int seed;
    do {
        seed = seeds(random);
    } while (seed == garden.getSeed());
    garden.changeSeed(seed);
    refreshGarden();
}

std::optional<int> Application::listlessIndex() const {
    if (listless) return listless_index;
    return std::nullopt;
}
void Application::stopListless() {
    listless.reset();
}
bool Application::showListlessScene(int index) {
    if (active_view == FLOWER_VIEW) {
        if (!flower.generate(static_cast<unsigned int>(index))) return false;
        last_text = std::to_string(index);
        refreshFlower();
    } else {
        garden.changeSeed(index);
        refreshGarden();
    }
    listless_index = index;
    return true;
}
void Application::startListless(int index) {
    if (!showListlessScene(index)) throw std::runtime_error("Could not generate listless index " + std::to_string(index));
    const auto next_update = std::chrono::steady_clock::now() + LISTLESS_INTERVAL;
    if (listless) {
        listless->next_update = next_update;
    } else {
        Camera camera = active_view == FLOWER_VIEW ? flower_camera : Camera(GARDEN_VIEW);
        camera.setWH(garden_camera.getW(), garden_camera.getH());
        listless.emplace(ListlessState{camera, next_update});
    }
}
void Application::updateListless(float delta_seconds, std::chrono::steady_clock::time_point now) {
    if (!listless) return;
    if (now >= listless->next_update) {
        const int next_index = listless_index == std::numeric_limits<int>::max() ? 0 : listless_index + 1;
        if (!showListlessScene(next_index)) {
            std::cerr << "Could not generate listless index " << next_index << '\n';
            stopListless();
            return;
        }
        listless->next_update += LISTLESS_INTERVAL;
        if (listless->next_update <= now) listless->next_update = now + LISTLESS_INTERVAL;
    }

    constexpr float full_turn = glm::radians(360.0f);
    const float next_phase = std::fmod(listless->sway_phase + delta_seconds * full_turn / 8.0f, full_turn);
    const float pitch = 3.0f * (std::sin(next_phase) - std::sin(listless->sway_phase));
    listless->camera.orbit(12.0f * delta_seconds, pitch);
    listless->sway_phase = next_phase;
}
Camera& Application::currentCamera() {
    if (listless) return listless->camera;
    if (active_view == GARDEN_GROUND_VIEW) return garden_ground_camera;
    return active_view == GARDEN_VIEW ? garden_camera : flower_camera;
}
void Application::scroll(float steps) {
    if (view() == GARDEN_VIEW) currentCamera().zoom(steps);
    else stopListless();
}
void Application::resize(int width, int height) {
    garden_camera.setWH(width, height);
    garden_ground_camera.setWH(width, height);
    flower_camera.setWH(width, height);
    if (listless) listless->camera.setWH(width, height);
}
void Application::refreshGarden() {
    garden.generateGarden();
    floor_data = garden.getFloor();
    garden_data = garden.getData();
}
void Application::refreshFlower() {
    flower_data = flower.getData();
    flower_camera.frameFlower(flower_data);
    if (listless) listless->camera.frameFlower(flower_data);
}
void Application::printHelp(std::ostream& out) const {
    out << "Tab to switch btwn garden and flower. 'g' to switch garden cameras. Escape to quit\n"
        << "Press 'p' to generate a random garden or flower.\n"
        << "In garden view, use the arrows to orbit and scroll to zoom.\n"
        << "In ground view, use WASD and arrows.\n"
        << "Terminal commands: view garden|ground|flower, seed <integer>, regenerate, flowers, help, quit\n"
        << "Use listless [start_index] to orbit and advance through scenes every 500 ms.\n"
        << "Flower view: generate <id or text>, load <file>, save <file>\n"
        << "Ground view: change_cluster <filename> uses the saved flower in the cluster under the camera.\n"
        << "Garden view: cluster <index> <flower_id>\n"
        << "Files live in flowers/\n";
}

bool Application::executeCommand(const std::string& line, std::ostream& out) {
    std::istringstream input(line);
    std::string command;

    if (!(input >> command)) return true;
    if (command != "listless") stopListless();

    try {
        if (command == "quit") { requireEnd(input); return false; }
        if (command == "help") { requireEnd(input); printHelp(out); }
        else if (command == "listless") {
            int index = listless_index;
            input >> std::ws;
            if (!input.eof()) {
                if (!(input >> index) || index < 0) throw std::invalid_argument("Use listless [nonnegative start index]");
                requireEnd(input);
            }
            startListless(index);
            out << "Listless at index " << index << '\n';
            
        } else if (command == "view") {
            std::string name;
            input >> name;
            requireEnd(input);
            if (name == "garden") setView(GARDEN_VIEW);
            else if (name == "ground") setView(GARDEN_GROUND_VIEW);
            else if (name == "flower") setView(FLOWER_VIEW);
            else throw std::invalid_argument("Use view garden, view ground, or view flower");
            out << "Viewing " << name << '\n';
            
        } else if (command == "seed") {
            int seed;
            if (!(input >> seed)) throw std::invalid_argument("Use seed <integer>");
            requireEnd(input);
            if (active_view != FLOWER_VIEW) {
                garden.changeSeed(seed);
                refreshGarden();
                out << "Garden seed " << seed << ", " << garden.getClusters().size() << " clusters\n";
            } else {
                flower_seed = seed;
                flower.changeSeed(seed);
                flower.generate(last_text);
                refreshFlower();
                out << "Flower seed " << seed << '\n';
            }

        } else if (command == "regenerate") {
            requireEnd(input);
            if (active_view != FLOWER_VIEW) {
                refreshGarden();
                out << "Garden regenerated with seed " << garden.getSeed() << ", "
                    << garden.getClusters().size() << " clusters\n";
            } else {
                flower.generate(last_text);
                refreshFlower();
                out << "Flower regenerated with seed " << flower_seed << '\n';
            }

        } else if (command == "generate") {
            if (active_view != FLOWER_VIEW) throw std::invalid_argument("Switch to flower view first");
            std::string text;
            std::getline(input >> std::ws, text);
            if (!flower.generate(text)) throw std::invalid_argument("Flower generation failed");
            last_text = text;
            refreshFlower();
            out << "Generated " << flower_data.positions.size() << " cubes\n";

        } else if (command == "load") {
            if (active_view != FLOWER_VIEW) throw std::invalid_argument("Switch to flower view first");
            const std::string filename = flowerFilename(input);
            if (!flower.loadData(filename))
                throw std::invalid_argument("Could not load flower");
            refreshFlower();
            out << "Loaded " << filename << " (" << flower_data.positions.size() << " cubes)\n";

        } else if (command == "save") {
            if (active_view != FLOWER_VIEW) throw std::invalid_argument("Switch to flower view first");
            const std::string filename = flowerFilename(input);
            fs::create_directories(FLOWER_DIR);
            if (!flower.saveData((fs::path(FLOWER_DIR) / filename).string()))
                throw std::runtime_error("Could not save flower");
            refreshFlower();
            const flower_id id = register_flower(flower_data);
            out << "Saved " << filename << " as flower_id " << id << ".\n";

        } else if (command == "flowers") {
            requireEnd(input);
            std::vector<flower_id> ids;
            for (const auto& entry : flowers_map) ids.push_back(entry.first);
            std::sort(ids.begin(), ids.end());
            for (flower_id id : ids) out << id << ": " << flowers_map.at(id).name << '\n';
            if (ids.empty()) out << "No saved flowers. Generate and save a flower first.\n";

        } else if (command == "change_cluster" || command == "change_clsuter") {
            if (active_view != GARDEN_GROUND_VIEW) throw std::invalid_argument("Switch to ground view first with view ground");
            const std::string filename = flowerFilename(input);
            const glm::vec3 eye = garden_ground_camera.getCoords();
            const auto index = garden.clusterIndexAt(eye.x, eye.z);
            if (!index) throw std::invalid_argument("The camera is outside the garden clusters");

            auto data = parse_flower_file(filename);
            if (!data) throw std::invalid_argument("Could not load flower file " + filename);
            garden.changeCluster(register_flower(std::move(*data)), *index);
            garden_data = garden.getData();
            out << "Cluster " << *index << " now uses " << filename << '\n';

        } else if (command == "cluster") {
            if (active_view == FLOWER_VIEW) throw std::invalid_argument("Switch to garden view first");
            int index, id;
            if (!(input >> index >> id)) throw std::invalid_argument("Use cluster <index> <flower_id>");
            requireEnd(input);
            garden.changeCluster(id, index);
            garden_data = garden.getData();
            out << "Cluster " << index << " now uses flower_id " << id << '\n';
            
        } else {
            out << "Unknown command. Type help for commands.\n";
        }
    } catch (const std::exception& error) {
        out << "Command error: " << error.what() << '\n';
    }
    out.flush();
    return true;
}
