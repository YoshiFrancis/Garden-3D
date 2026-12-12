#ifndef GARDEN_APPLICATION_HPP
#define GARDEN_APPLICATION_HPP

#include "camera.hpp"
#include "flower.hpp"
#include "garden.hpp"
#include <chrono>
#include <iosfwd>
#include <optional>

namespace garden_3d {

class Application {
public:
    Application();
    CameraType view() const;
    void setView(CameraType view);
    void toggleView();
    void toggleGardenView();
    void regenerateRandom();
    std::optional<int> listlessIndex() const;
    void stopListless();
    void updateListless(float delta_seconds,
                        std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now());
    Camera& currentCamera();
    void scroll(float steps);
    void resize(int width, int height);
    // Returns false for quit. Invalid commands leave the viewer running.
    bool executeCommand(const std::string& line, std::ostream& output);
    void printHelp(std::ostream& output) const;
    const Floor& floor() const { return floor_data; }
    const GardenData& gardenData() const { return garden_data; }
    const FlowerData& flowerData() const { return flower_data; }
    const Garden& currentGarden() const { return garden; }

private:
    struct ListlessState {
        Camera camera;
        std::chrono::steady_clock::time_point next_update;
        float sway_phase = 0.0f;
    };

    Garden garden;
    Flower flower;
    Camera garden_camera{GARDEN_VIEW};
    Camera garden_ground_camera{GARDEN_GROUND_VIEW};
    Camera flower_camera{FLOWER_VIEW};
    CameraType active_view = GARDEN_VIEW;
    CameraType garden_view = GARDEN_VIEW;
    Floor floor_data;
    GardenData garden_data;
    FlowerData flower_data;
    std::string last_text;
    int flower_seed = 100;
    std::optional<ListlessState> listless;
    int listless_index = 0;
    void refreshGarden();
    void refreshFlower();
    bool showListlessScene(int index);
    void startListless(int index);
};

} // namespace garden_3d
#endif
