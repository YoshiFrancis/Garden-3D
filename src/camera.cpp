#define NOMINMAX
#include "camera.hpp"
#include "garden.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

using namespace garden_3d;

Camera::Camera(const CameraType cType) : camType(cType) {
    switch (cType) {
        case GARDEN_VIEW:
            camCenter = glm::vec3(GARDEN_WORLD_WIDTH * 0.5f, 0.0f, GARDEN_WORLD_LENGTH * 0.5f);
            camCoords = camCenter + glm::vec3(0.0f, 80.0f * TILE_SIZE, 80.0f * TILE_SIZE);
            break;
        case GARDEN_GROUND_VIEW:
            camCoords = glm::vec3(GARDEN_WORLD_WIDTH * 0.5f, 48.0f, GARDEN_WORLD_LENGTH * 0.5f);
            camCenter = camCoords + glm::vec3(0.0f, -0.2f, -1.0f);
            fovy = 55.0f;
            break;
        case FLOWER_VIEW:
            camCoords = glm::vec3(28.0f, 28.0f, 36.0f);
            camCenter = glm::vec3(8.0f, 8.0f, 8.0f);
            break;
    }
    updateViewProj();
}

Camera::Camera(const glm::vec3 eye, const glm::vec3 center, const glm::vec3 up,
               const CameraType cType)
    : camType(cType), camCoords(eye), camCenter(center), camUp(up) {
    updateViewProj();
}

void Camera::updateViewProj() {
    float aspect = static_cast<float>(width) / height;
    view = calCameraMat(camCoords, camCenter, camUp);

    float near_plane = camType == GARDEN_VIEW ? 1.0f : 0.1f;
    float far_plane = camType == FLOWER_VIEW ? 500.0f : 500.0f * TILE_SIZE;
    proj = glm::perspective(glm::radians(fovy), aspect, near_plane, far_plane);
}

void Camera::orbit(float yaw_degrees, float pitch_degrees) {
    if (camType == GARDEN_GROUND_VIEW) return;

    glm::vec3 offset = camCoords - camCenter;
    float radius = glm::length(offset);
    if (radius < 0.001f) {
        return;
    }

    // helpful resoruce for yaw pitch roll
    // https://learnopengl.com/Getting-started/Camera

    float yaw = glm::atan(offset.x, offset.z) + glm::radians(yaw_degrees);

    float pitch = glm::clamp(
        glm::asin(glm::clamp(offset.y / radius, -1.0f, 1.0f))
            + glm::radians(pitch_degrees),
        glm::radians(10.0f), glm::radians(85.0f));

    camCoords = camCenter + radius * glm::vec3(
        glm::cos(pitch) * glm::sin(yaw), glm::sin(pitch),
        glm::cos(pitch) * glm::cos(yaw));
    camUp = glm::vec3(0.0f, 1.0f, 0.0f);
    updateViewProj();
}

void Camera::zoom(float scroll_steps) {
    constexpr float min_distance = 3.0f * TILE_SIZE;
    constexpr float max_distance = 160.0f * TILE_SIZE;

    if (camType != GARDEN_VIEW || scroll_steps == 0.0f || !std::isfinite(scroll_steps)) return;

    glm::vec3 offset = camCoords - camCenter;
    float distance = glm::length(offset);
    if (distance < 0.001f) return;

    float new_distance = std::clamp(distance * std::pow(0.85f, scroll_steps),
                                          min_distance, max_distance);
    camCoords = camCenter + offset * (new_distance / distance);
    updateViewProj();
}

void Camera::look(float yaw_degrees, float pitch_degrees) {
    if (camType != GARDEN_GROUND_VIEW) return;

    glm::vec3 offset = camCenter - camCoords;
    float distance = glm::length(offset);

    if (distance < 0.001f) return;

    float yaw = glm::atan(offset.x, -offset.z) + glm::radians(yaw_degrees);
    float pitch = glm::clamp(
        glm::asin(glm::clamp(offset.y / distance, -1.0f, 1.0f)) + glm::radians(pitch_degrees),
        glm::radians(-85.0f), glm::radians(85.0f));
    camCenter = camCoords + glm::vec3(glm::cos(pitch) * glm::sin(yaw), glm::sin(pitch),
                                      -glm::cos(pitch) * glm::cos(yaw));
    updateViewProj();
}

void Camera::walk(float forward_distance, float right_distance) {
    constexpr float edge_margin = 0.5f; // how close to edge i can go

    if (camType != GARDEN_GROUND_VIEW) return;

    glm::vec3 offset = camCenter - camCoords;
    glm::vec3 horizontal(offset.x, 0.0f, offset.z);
    float length = glm::length(horizontal);
    if (length < 0.001f) return;

    glm::vec3 forward = horizontal / length;
    glm::vec3 right(-forward.z, 0.0f, forward.x);
    glm::vec3 next = camCoords + forward * forward_distance + right * right_distance;

    camCoords.x = glm::clamp(next.x, edge_margin, GARDEN_WORLD_WIDTH - edge_margin);
    camCoords.z = glm::clamp(next.z, edge_margin, GARDEN_WORLD_LENGTH - edge_margin);
    camCenter = camCoords + offset;
    updateViewProj();
}

void Camera::frameFlower(const FlowerData& flower) {
    if (camType != FLOWER_VIEW || flower.positions.empty()) return;
    glm::vec3 minimum = flower.positions.front();
    glm::vec3 maximum = minimum;
    for (const auto& p : flower.positions) {
        minimum = glm::min(minimum, p);
        maximum = glm::max(maximum, p);
    }
    maximum += glm::vec3(1.0f);
    glm::vec3 direction = glm::normalize(camCoords - camCenter);
    camCenter = (minimum + maximum) * 0.5f;
    float radius = glm::length(maximum - minimum) * 0.5f;
    float vertical_angle = glm::radians(fovy) * 0.5f;
    float horizontal_angle = glm::atan(glm::tan(vertical_angle) * float(width) / height);
    float distance = 1.15f * radius / glm::sin(std::min(vertical_angle, horizontal_angle));
    camCoords = camCenter + direction * distance;
    updateViewProj();
}

glm::mat4 Camera::calCameraMat(const glm::vec3 eye, const glm::vec3 center,
                                const glm::vec3 up) {
    return glm::lookAt(eye, center, up);
}

glm::mat4 Camera::rotate(const float degree, const glm::vec3 axis) {
  // degree: rotation degree
  // axis: which axis to rotate around

  float radians = glm::radians(degree);
  glm::mat4 res = glm::mat4(1.0f);

  if (axis.x == 1.0f) {
    glm::mat4 x_axis_rotation = glm::mat4(1.0f);
    x_axis_rotation[1][1] = glm::cos(radians);
    x_axis_rotation[1][2] = glm::sin(radians);
    x_axis_rotation[2][1] = -glm::sin(radians);
    x_axis_rotation[2][2] = glm::cos(radians);
    res = x_axis_rotation;
  } else if (axis.y == 1.0f) {
    glm::mat4 y_axis_rotation = glm::mat4(1.0f);
    y_axis_rotation[0][0] = glm::cos(radians);
    y_axis_rotation[0][2] = -glm::sin(radians);
    y_axis_rotation[2][0] = glm::sin(radians);
    y_axis_rotation[2][2] = glm::cos(radians);
    res = y_axis_rotation;
  } else {
    glm::mat4 z_axis_rotation = glm::mat4(1.0f);
    z_axis_rotation[0][0] = glm::cos(radians);
    z_axis_rotation[0][1] = glm::sin(radians);
    z_axis_rotation[1][0] = -glm::sin(radians);
    z_axis_rotation[1][1] = glm::cos(radians);
    res = z_axis_rotation;
  }
  return res;
}

glm::mat4 Camera::translate(const glm::vec3 v) {
  glm::mat4 res = glm::mat4(1.0f);
  res[3] = glm::vec4(v, 1.0f);
  return res;
}
