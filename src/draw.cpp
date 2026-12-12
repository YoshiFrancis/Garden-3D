#include "draw.hpp"

#include <cstddef>
#include <stdexcept>

#include "gl_core_3_3.h"


namespace {

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
};

// The two edges set the face's size and orientation. Their cross product
// points outward; choose their order to make that the visible side.
// Color uses normalized RGB values in [0, 1].
void append_face(std::vector<Vertex>& vertices,
                 const glm::vec3& corner,
                 const glm::vec3& first_edge,
                 const glm::vec3& second_edge,
                 const glm::vec3& color) {
    const glm::vec3 normal = glm::normalize(glm::cross(first_edge, second_edge));
    const glm::vec3 first_corner = corner + first_edge;
    const glm::vec3 opposite_corner = corner + first_edge + second_edge;
    const glm::vec3 second_corner = corner + second_edge;

    // A rectangular face consists of two triangles sharing a diagonal.
    for (const glm::vec3& position : {corner, first_corner, opposite_corner,
                                     corner, opposite_corner, second_corner}) {
        vertices.push_back({position, normal, color});
    }
}

void draw_vertices(const std::vector<Vertex>& vertices,
                   const garden_3d::GardenData* instances = nullptr) {
    if (vertices.empty()) return;
    GLint previousVao = 0;
    GLint previousBuffer = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previousBuffer);

    GLuint vao = 0;
    GLuint vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), GL_STREAM_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, color)));
    GLint program = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    const GLint instanced_location = glGetUniformLocation(program, "instanced");
    glUniform1i(instanced_location, instances ? GL_TRUE : GL_FALSE);
    GLuint instance_buffer = 0;
    if (instances) {
        struct Instance { glm::vec3 position; glm::vec3 color; };
        std::vector<Instance> blocks;
        blocks.reserve(instances->positions.size());
        for (std::size_t i = 0; i < instances->positions.size(); ++i) {
            blocks.push_back({instances->positions[i], instances->colors[i] / 255.0f});
        }
        glGenBuffers(1, &instance_buffer);
        glBindBuffer(GL_ARRAY_BUFFER, instance_buffer);
        glBufferData(GL_ARRAY_BUFFER, blocks.size() * sizeof(Instance),
                     blocks.data(), GL_STREAM_DRAW);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Instance),
                              reinterpret_cast<const void*>(offsetof(Instance, color)));
        glVertexAttribDivisor(2, 1);
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Instance),
                              reinterpret_cast<const void*>(offsetof(Instance, position)));
        glVertexAttribDivisor(3, 1);
        glDrawArraysInstanced(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()),
                              static_cast<GLsizei>(blocks.size()));
    } else {
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
    }
    glUniform1i(instanced_location, GL_FALSE);

    glBindVertexArray(static_cast<GLuint>(previousVao));
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previousBuffer));
    if (instance_buffer) glDeleteBuffers(1, &instance_buffer);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

} // namespace

void garden_3d::draw_floor(const Floor& floor) {
    
    if (floor.grid_pos.size() != floor.grid_colors.size()) {
        throw std::invalid_argument("Each floor tile must have a color");
    }
    if (floor.grid_pos.empty()) {
        return;
    }

    std::vector<Vertex> vertices;
    vertices.reserve(floor.grid_pos.size() * 6);

    for (int idx = 0; idx < floor.grid_pos.size(); ++idx) {
        const float x = floor.grid_pos[idx].x * TILE_SIZE;
        const float z = floor.grid_pos[idx].y * TILE_SIZE;

        append_face(vertices, glm::vec3(x, 0.0f, z),
                    glm::vec3(0.0f, 0.0f, TILE_SIZE),
                    glm::vec3(TILE_SIZE, 0.0f, 0.0f), floor.grid_colors[idx]);
    }

    draw_vertices(vertices);
}

void garden_3d::draw_data(const GardenData& data) {
    if (data.positions.size() != data.colors.size())
        throw std::invalid_argument("Each cube must have a color");
    if (data.positions.empty()) return;

    // One cube mesh, with a separate position/color instance for each block.
    // All six faces reuse the same rectangular-face helper as the floor.
    std::vector<Vertex> cube;
    const glm::vec3 white(1.0f);
    append_face(cube, {0, 0, 0}, {1, 0, 0}, {0, 0, 1}, white); // bottom
    append_face(cube, {0, 1, 0}, {0, 0, 1}, {1, 0, 0}, white); // top
    append_face(cube, {0, 0, 1}, {1, 0, 0}, {0, 1, 0}, white); // front
    append_face(cube, {0, 0, 0}, {0, 1, 0}, {1, 0, 0}, white); // back
    append_face(cube, {0, 0, 0}, {0, 0, 1}, {0, 1, 0}, white); // left
    append_face(cube, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, white); // right
    draw_vertices(cube, &data);
}

void garden_3d::draw_data(const std::vector<FlowerData>& flowers) {
    GardenData blocks;
    for (const FlowerData& flower : flowers) {
        if (flower.positions.size() != flower.colors.size())
            throw std::invalid_argument("Each cube must have a color");
        blocks.positions.insert(blocks.positions.end(), flower.positions.begin(), flower.positions.end());
        blocks.colors.insert(blocks.colors.end(), flower.colors.begin(), flower.colors.end());
    }
    draw_data(blocks);
}

void garden_3d::clear_world() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
