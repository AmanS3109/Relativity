#pragma once
#include <glad/gl.h>
#include <vector>
#include <cmath>
#include <glm/glm.hpp>

// =============================================================================
// Procedural Mesh Generation — Spheres, Grids, Orbits, Lines
// =============================================================================

namespace rendering {

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
    glm::vec2 texCoord;
};

class Mesh {
public:
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    GLenum drawMode = GL_TRIANGLES;

    Mesh() = default;

    void setup() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                     vertices.data(), GL_DYNAMIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                     indices.data(), GL_DYNAMIC_DRAW);

        // Position
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(0);
        // Normal
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                             (void*)offsetof(Vertex, normal));
        glEnableVertexAttribArray(1);
        // Color
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                             (void*)offsetof(Vertex, color));
        glEnableVertexAttribArray(2);
        // TexCoord
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                             (void*)offsetof(Vertex, texCoord));
        glEnableVertexAttribArray(3);

        glBindVertexArray(0);
    }

    void updateVertexData() {
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(Vertex), vertices.data());
    }

    void draw() const {
        glBindVertexArray(VAO);
        if (indices.empty()) {
            glDrawArrays(drawMode, 0, (GLsizei)vertices.size());
        } else {
            glDrawElements(drawMode, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
        }
        glBindVertexArray(0);
    }

    ~Mesh() {
        if (VAO) { glDeleteVertexArrays(1, &VAO); glDeleteBuffers(1, &VBO); glDeleteBuffers(1, &EBO); }
    }

    Mesh(Mesh&& o) noexcept : VAO(o.VAO), VBO(o.VBO), EBO(o.EBO),
        vertices(std::move(o.vertices)), indices(std::move(o.indices)), drawMode(o.drawMode)
    { o.VAO = o.VBO = o.EBO = 0; }
    Mesh& operator=(Mesh&& o) noexcept {
        if (this != &o) {
            if (VAO) { glDeleteVertexArrays(1, &VAO); glDeleteBuffers(1, &VBO); glDeleteBuffers(1, &EBO); }
            VAO = o.VAO; VBO = o.VBO; EBO = o.EBO;
            vertices = std::move(o.vertices); indices = std::move(o.indices); drawMode = o.drawMode;
            o.VAO = o.VBO = o.EBO = 0;
        }
        return *this;
    }
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
};

// =============================================================================
// Mesh Generators
// =============================================================================

// Generate a UV sphere
inline Mesh generateSphere(float radius, int sectors, int stacks, glm::vec3 color) {
    Mesh mesh;
    const float PI = 3.14159265358979f;

    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = PI / 2.0f - (float)i * PI / stacks;
        float xy = radius * cosf(stackAngle);
        float z  = radius * sinf(stackAngle);

        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = 2.0f * PI * (float)j / sectors;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);

            Vertex v;
            v.position = glm::vec3(x, z, y);
            v.normal   = glm::normalize(glm::vec3(x, z, y));
            v.color    = color;
            v.texCoord = glm::vec2((float)j / sectors, (float)i / stacks);
            mesh.vertices.push_back(v);
        }
    }

    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < sectors; ++j) {
            int first = i * (sectors + 1) + j;
            int second = first + sectors + 1;
            mesh.indices.push_back(first);
            mesh.indices.push_back(second);
            mesh.indices.push_back(first + 1);
            mesh.indices.push_back(second);
            mesh.indices.push_back(second + 1);
            mesh.indices.push_back(first + 1);
        }
    }

    return mesh;
}

// Generate a flat grid for spacetime fabric visualization
// Grid is in the XZ plane, centered at origin
inline Mesh generateGrid(float size, int divisions, glm::vec3 color) {
    Mesh mesh;
    float step = size / divisions;
    float half = size / 2.0f;

    for (int i = 0; i <= divisions; ++i) {
        for (int j = 0; j <= divisions; ++j) {
            Vertex v;
            v.position = glm::vec3(-half + j * step, 0.0f, -half + i * step);
            v.normal   = glm::vec3(0.0f, 1.0f, 0.0f);
            v.color    = color;
            v.texCoord = glm::vec2((float)j / divisions, (float)i / divisions);
            mesh.vertices.push_back(v);
        }
    }

    for (int i = 0; i < divisions; ++i) {
        for (int j = 0; j < divisions; ++j) {
            int tl = i * (divisions + 1) + j;
            int tr = tl + 1;
            int bl = (i + 1) * (divisions + 1) + j;
            int br = bl + 1;
            mesh.indices.push_back(tl);
            mesh.indices.push_back(bl);
            mesh.indices.push_back(tr);
            mesh.indices.push_back(tr);
            mesh.indices.push_back(bl);
            mesh.indices.push_back(br);
        }
    }

    return mesh;
}

// Apply spacetime curvature deformation to a grid mesh
// mass_pos: position of the mass (in grid coordinates)
// rs_vis: visual Schwarzschild radius (controls depth of curvature well)
// strength: controls how deep the curvature well goes
inline void deformGridByCurvature(Mesh& grid, glm::vec3 mass_pos, float rs_vis, float strength) {
    for (auto& v : grid.vertices) {
        float dx = v.position.x - mass_pos.x;
        float dz = v.position.z - mass_pos.z;
        float r = std::sqrt(dx * dx + dz * dz);
        float r_clamped = std::max(r, rs_vis * 0.5f);

        // Gravity well: depth = -strength * rs / r
        // Deepest at center (small r), flattens toward zero at large r
        // This is the classic "bowling ball on trampoline" visualization
        float depth = -strength * rs_vis / r_clamped;
        v.position.y = depth;

        // Recompute normal from gradient of the well
        // dz/dx = strength * rs * dx / r^3, dz/dz_grid = strength * rs * dz / r^3
        float r3 = r_clamped * r_clamped * r_clamped;
        float nx = -strength * rs_vis * dx / r3;
        float nz = -strength * rs_vis * dz / r3;
        v.normal = glm::normalize(glm::vec3(nx, 1.0f, nz));

        // Color by depth: deeper = more red/orange, flat = blue
        float t = std::min(1.0f, std::abs(depth) / (strength * 1.5f));
        v.color = glm::vec3(0.1f + 0.85f * t, 0.4f * (1.0f - t) + 0.15f * t, 0.85f * (1.0f - t));
    }
}

// Generate a circle/orbit path in the XZ plane
inline Mesh generateOrbitRing(float radius, int segments, glm::vec3 color, float y = 0.0f) {
    Mesh mesh;
    mesh.drawMode = GL_LINE_LOOP;
    const float PI = 3.14159265358979f;

    for (int i = 0; i < segments; ++i) {
        float angle = 2.0f * PI * (float)i / segments;
        Vertex v;
        v.position = glm::vec3(radius * cosf(angle), y, radius * sinf(angle));
        v.normal   = glm::vec3(0.0f, 1.0f, 0.0f);
        v.color    = color;
        v.texCoord = glm::vec2((float)i / segments, 0.0f);
        mesh.vertices.push_back(v);
    }

    return mesh;
}

// Generate a line strip from a series of 3D points
inline Mesh generateLinePath(const std::vector<glm::vec3>& points, glm::vec3 color) {
    Mesh mesh;
    mesh.drawMode = GL_LINE_STRIP;

    for (const auto& p : points) {
        Vertex v;
        v.position = p;
        v.normal   = glm::vec3(0.0f, 1.0f, 0.0f);
        v.color    = color;
        v.texCoord = glm::vec2(0.0f);
        mesh.vertices.push_back(v);
    }

    return mesh;
}

// Generate a line strip with per-vertex colors
inline Mesh generateColoredLinePath(const std::vector<glm::vec3>& points,
                                     const std::vector<glm::vec3>& colors) {
    Mesh mesh;
    mesh.drawMode = GL_LINE_STRIP;

    for (size_t i = 0; i < points.size(); ++i) {
        Vertex v;
        v.position = points[i];
        v.normal   = glm::vec3(0.0f, 1.0f, 0.0f);
        v.color    = (i < colors.size()) ? colors[i] : glm::vec3(1.0f);
        v.texCoord = glm::vec2(0.0f);
        mesh.vertices.push_back(v);
    }

    return mesh;
}

// Generate event horizon sphere (black with subtle glow)
inline Mesh generateEventHorizon(float rs_vis, int sectors = 32, int stacks = 16) {
    return generateSphere(rs_vis, sectors, stacks, glm::vec3(0.02f, 0.02f, 0.05f));
}

// Generate a simple axis indicator (3 colored lines)
inline Mesh generateAxes(float length) {
    Mesh mesh;
    mesh.drawMode = GL_LINES;

    // X axis - Red
    mesh.vertices.push_back({{0,0,0}, {1,0,0}, {1,0,0}, {0,0}});
    mesh.vertices.push_back({{length,0,0}, {1,0,0}, {1,0,0}, {1,0}});
    // Y axis - Green
    mesh.vertices.push_back({{0,0,0}, {0,1,0}, {0,1,0}, {0,0}});
    mesh.vertices.push_back({{0,length,0}, {0,1,0}, {0,1,0}, {0,1}});
    // Z axis - Blue
    mesh.vertices.push_back({{0,0,0}, {0,0,1}, {0,0,1}, {0,0}});
    mesh.vertices.push_back({{0,0,length}, {0,0,1}, {0,0,1}, {1,1}});

    return mesh;
}

} // namespace rendering
