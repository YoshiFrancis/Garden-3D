#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "application.hpp"
#include "draw.hpp"
#include "garden.hpp"
#include "util.hpp"
#include "terminal_input.hpp"
#include <glm/gtc/type_ptr.hpp>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace {

GLFWwindow* window = nullptr;
std::unique_ptr<garden_3d::Application> application;

void framebufferSize(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
    application->resize(width, height);
}

void key(GLFWwindow* window, int key, int, int action, int) {
    if (action == GLFW_PRESS || action == GLFW_REPEAT) application->stopListless();
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_TAB) {
        application->toggleView();
    } else if (key == GLFW_KEY_G) {
        application->toggleGardenView();
    } else if (key == GLFW_KEY_P) {
        application->regenerateRandom();
    }
}

void mouseButton(GLFWwindow*, int, int action, int) {
    if (action == GLFW_PRESS) application->stopListless();
}

void scroll(GLFWwindow*, double, double y_offset) {
    application->scroll(static_cast<float>(y_offset));
}

void updateCamera(float delta_seconds) {
    const float yaw = float(glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                    - float(glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS);
    const float pitch = float(glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                      - float(glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS);
    const float forward = float(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
                        - float(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS);
    const float right = float(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
                      - float(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS);
    if (yaw == 0.0f && pitch == 0.0f && forward == 0.0f && right == 0.0f) return;

    application->stopListless();
    auto& camera = application->currentCamera();
    const bool ground_view = application->view() == garden_3d::GARDEN_GROUND_VIEW;
    const float angle = 60.0f * delta_seconds;
    if (yaw != 0.0f || pitch != 0.0f) {
        if (ground_view) camera.look(yaw * angle, pitch * angle);
        else camera.orbit(yaw * angle, pitch * angle);
    }

    if (!ground_view || (forward == 0.0f && right == 0.0f)) return;

    const glm::vec2 movement(forward, right);
    const float distance = 2.0f * garden_3d::TILE_SIZE * delta_seconds / glm::length(movement);
    camera.walk(forward * distance, right * distance);
}

void initGLFW() {
    glfwSetErrorCallback([](int, const char* description) {
        std::cerr << "GLFW error: " << description << '\n';
    });
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    window = glfwCreateWindow(800, 800, "Garden view", nullptr, nullptr);
    if (!window) {
        throw std::runtime_error("Failed to create an OpenGL 3.3 window");
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebufferSize);
    glfwSetKeyCallback(window, key);
    glfwSetMouseButtonCallback(window, mouseButton);
    glfwSetScrollCallback(window, scroll);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    framebufferSize(window, width, height);
}

} // namespace

int main(int argc, char** argv) {
    GLuint shader = 0;
    std::vector<GLuint> stages;
    int result = 0;

    try {
        application = std::make_unique<garden_3d::Application>();
        initGLFW();
        shader = linkProgram(stages);
        GLuint vertex_shader = compileShader(GL_VERTEX_SHADER, "shaders/v.glsl");
        GLuint frag_shader = compileShader(GL_FRAGMENT_SHADER, "shaders/f.glsl");
        stages.push_back(vertex_shader);
        stages.push_back(frag_shader);
        shader = linkProgram(stages);
        for (GLuint stage : stages) {
            glDeleteShader(stage);
        }
        stages.clear();
        GLint xform_location = glGetUniformLocation(shader, "xform");

        TerminalInput terminal;
        application->printHelp(std::cout);

        std::cout << "Loaded " << garden_3d::flowers_map.size() << " saved flowers; "
                  << application->currentGarden().getClusters().size() << " clusters.\n";

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glEnable(GL_DEPTH_TEST);

        double previous_time = glfwGetTime();
        int frames = 0;
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();

            for (const std::string& line : terminal.pollLines()) {
                if (!application->executeCommand(line, std::cout)) {
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                    break;
                }
            }
            if (glfwWindowShouldClose(window)) break;

            const double current_time = glfwGetTime();

            const float delta_seconds = std::min(float(current_time - previous_time), 0.1f);
            previous_time = current_time;
            updateCamera(delta_seconds);

            application->updateListless(delta_seconds);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glUseProgram(shader);

            auto& camera = application->currentCamera();
            const glm::mat4 xform = camera.getProj() * camera.getView();
            glUniformMatrix4fv(xform_location, 1, GL_FALSE, glm::value_ptr(xform));
            const bool garden_view = application->view() != garden_3d::FLOWER_VIEW;
            const bool ground_view = application->view() == garden_3d::GARDEN_GROUND_VIEW;

            if (garden_view) {
                garden_3d::draw_floor(application->floor());
                garden_3d::draw_data(application->gardenData());
            } else { // flower_view
                garden_3d::draw_data(std::vector<garden_3d::FlowerData>{application->flowerData()});
            }

            glUseProgram(0);

            glfwSwapBuffers(window);
        }
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        result = 1;
    }

    // Release GL resources while the window's context is still current.
    for (GLuint stage : stages) {
        glDeleteShader(stage);
    }
    if (shader) {
        glDeleteProgram(shader);
    }
    if (window) {
        glfwDestroyWindow(window);
    }
    glfwTerminate();
    return result;
}
