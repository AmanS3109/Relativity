// =============================================================================
// Relativity 3D Simulation Engine — Main Entry Point
// Proves Einstein's General & Special Relativity through interactive 3D demos
// =============================================================================

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <sstream>
#include <iomanip>

// Physics
#include "physics/constants.h"
#include "physics/schwarzschild.h"
#include "physics/lorentz.h"
#include "physics/gps_relativity.h"
#include "physics/orbital_mechanics.h"

// Rendering
#include "rendering/shader.h"
#include "rendering/camera.h"
#include "rendering/mesh.h"
#include "rendering/hud.h"

// =============================================================================
// Globals
// =============================================================================

const unsigned int SCR_WIDTH  = 1600;
const unsigned int SCR_HEIGHT = 900;

rendering::Camera camera;
rendering::SimParams params;

float deltaTime = 0.0f;
float lastFrame = 0.0f;
float lastMouseX = SCR_WIDTH / 2.0f;
float lastMouseY = SCR_HEIGHT / 2.0f;
bool  firstMouse = true;
bool  mouseCapture = false;

// =============================================================================
// Callbacks
// =============================================================================

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    if (!ImGui::GetIO().WantCaptureMouse)
        camera.processScroll((float)yoffset);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (ImGui::GetIO().WantCaptureMouse) {
        lastMouseX = (float)xpos;
        lastMouseY = (float)ypos;
        return;
    }

    float xoffset = (float)xpos - lastMouseX;
    float yoffset = lastMouseY - (float)ypos;
    lastMouseX = (float)xpos;
    lastMouseY = (float)ypos;

    if (mouseCapture) {
        camera.processMouseMovement(xoffset, yoffset);
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        mouseCapture = (action == GLFW_PRESS);
    }
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (!ImGui::GetIO().WantCaptureKeyboard) {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.processKeyboard(0, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.processKeyboard(1, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.processKeyboard(2, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.processKeyboard(3, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera.processKeyboard(4, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) camera.processKeyboard(5, deltaTime);
    }
}

// =============================================================================
// Embedded Shader Sources (fallback if files not found)
// =============================================================================

static const char* basicVertSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in vec2 aTexCoord;
out vec3 FragPos; out vec3 Normal; out vec3 Color; out vec2 TexCoord;
uniform mat4 model; uniform mat4 view; uniform mat4 projection;
void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    Color = aColor; TexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
})";

static const char* basicFragSrc = R"(
#version 330 core
in vec3 FragPos; in vec3 Normal; in vec3 Color; in vec2 TexCoord;
out vec4 FragColor;
uniform vec3 lightPos; uniform vec3 lightColor; uniform vec3 viewPos;
uniform float ambientStrength; uniform float specularStrength; uniform float emissionStrength;
void main() {
    float ambient = ambientStrength;
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(norm, halfwayDir), 0.0), 64.0);
    vec3 result = (ambient + diff) * Color * lightColor + specularStrength * spec * lightColor + emissionStrength * Color;
    FragColor = vec4(result, 1.0);
})";

static const char* gridVertSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in vec2 aTexCoord;
out vec3 FragPos; out vec3 Normal; out vec3 Color; out vec2 TexCoord; out float Depth;
uniform mat4 model; uniform mat4 view; uniform mat4 projection;
void main() {
    vec4 worldPos = model * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;
    Normal = mat3(transpose(inverse(model))) * aNormal;
    Color = aColor; TexCoord = aTexCoord; Depth = aPos.y;
    gl_Position = projection * view * worldPos;
})";

static const char* gridFragSrc = R"(
#version 330 core
in vec3 FragPos; in vec3 Normal; in vec3 Color; in vec2 TexCoord; in float Depth;
out vec4 FragColor;
uniform vec3 lightPos; uniform vec3 lightColor; uniform vec3 viewPos;
uniform float gridLineWidth; uniform float gridSpacing;
void main() {
    float lineX = abs(fract(TexCoord.x / gridSpacing + 0.5) - 0.5);
    float lineZ = abs(fract(TexCoord.y / gridSpacing + 0.5) - 0.5);
    float line = min(lineX, lineZ);
    float gridFactor = 1.0 - smoothstep(0.0, gridLineWidth, line);
    float depthNorm = clamp(abs(Depth) / 5.0, 0.0, 1.0);
    vec3 shallowColor = vec3(0.05, 0.15, 0.4);
    vec3 midColor = vec3(0.4, 0.1, 0.6);
    vec3 deepColor = vec3(0.9, 0.3, 0.1);
    vec3 baseColor = depthNorm < 0.5 ? mix(shallowColor, midColor, depthNorm * 2.0) : mix(midColor, deepColor, (depthNorm - 0.5) * 2.0);
    vec3 gridColor = baseColor * 1.5 + vec3(0.2);
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0) * 0.6 + 0.4;
    vec3 surfaceColor = mix(baseColor * 0.3, gridColor, gridFactor);
    vec3 result = surfaceColor * diff * lightColor;
    float alpha = 0.7 + 0.3 * gridFactor;
    FragColor = vec4(result, alpha);
})";

// =============================================================================
// Physics Validation Mode
// =============================================================================

int run_validation() {
    std::cout << "\n========================================\n";
    std::cout << " RELATIVITY PHYSICS VALIDATION SUITE\n";
    std::cout << "========================================\n\n";

    int pass = 0, fail = 0;

    auto check = [&](const std::string& name, double computed, double expected, double tolerance) {
        double error = std::abs(computed - expected);
        bool ok = error <= tolerance;
        std::cout << (ok ? "[PASS]" : "[FAIL]") << " " << name << "\n"
                  << "  Computed: " << std::fixed << std::setprecision(6) << computed
                  << "  Expected: " << expected
                  << "  Error: " << error
                  << "  Tolerance: " << tolerance << "\n\n";
        if (ok) pass++; else fail++;
    };

    // 1. GPS Time Drift
    auto gps = physics::GPSRelativity::calculate_standard();
    check("GPS Daily Drift (us/day)", gps.daily_drift_us, 38.7, 1.0);
    check("GPS SR Component (us/day)", gps.sr_daily_us, -7.2, 0.5);
    check("GPS GR Component (us/day)", gps.gr_daily_us, 45.9, 0.5);

    // 2. Schwarzschild Radius (Sun)
    double rs_sun = physics::schwarzschild_radius(physics::M_SUN);
    check("Schwarzschild Radius - Sun (m)", rs_sun, 2953.3, 1.0);

    // 3. Lorentz Factor
    double g09 = physics::LorentzTransform::gamma(0.9 * physics::C);
    check("Lorentz gamma at 0.9c", g09, 2.294, 0.001);

    double g0866 = physics::LorentzTransform::gamma(0.866 * physics::C);
    check("Lorentz gamma at 0.866c", g0866, 2.0, 0.01);

    // 4. Mercury Precession
    auto mercury = physics::OrbitalMechanics::mercury_precession();
    check("Mercury Precession (arcsec/century)", mercury.precession_per_century_arcsec, 42.98, 1.0);

    // 5. Light Deflection (Sun, grazing)
    physics::SchwarzschildMetric sun_metric(physics::M_SUN);
    double deflection = sun_metric.weak_deflection(physics::R_SUN);
    double deflection_arcsec = deflection * physics::ARCSEC_PER_RAD;
    check("Light Deflection - Sun (arcsec)", deflection_arcsec, 1.75, 0.01);

    // 6. Twin Paradox
    auto twins = physics::LorentzTransform::twin_paradox(
        4.0 * 9.461e15, // 4 light-years
        0.866 * physics::C
    );
    check("Twin Paradox time ratio at 0.866c", twins.time_ratio, 2.0, 0.02);

    // Summary
    std::cout << "========================================\n";
    std::cout << " RESULTS: " << pass << " passed, " << fail << " failed\n";
    std::cout << "========================================\n";

    return fail == 0 ? 0 : 1;
}

// =============================================================================
// HUD Rendering (Dear ImGui)
// =============================================================================

void renderHUD(const physics::GPSResult& gps,
               const physics::LorentzTransform::TwinParadoxResult& twins,
               const physics::PrecessionResult& mercury_prec,
               double mercuryMeasuredPrec) {

    // Main control window
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(380, 0), ImGuiCond_FirstUseEver);

    ImGui::Begin("Relativity Simulation Engine", nullptr,
                 ImGuiWindowFlags_NoCollapse);

    // Simulation selector
    ImGui::Text("SIMULATION");
    ImGui::Separator();
    const char* simNames[] = {
        "1: GPS Time Drift (SR + GR)",
        "2: Schwarzschild Black Hole",
        "3: Twin Paradox (SR)",
        "4: Mercury Precession (GR)"
    };
    int simIdx = (int)params.activeSimulation;
    if (ImGui::Combo("Active", &simIdx, simNames, 4)) {
        params.activeSimulation = (rendering::SimulationType)simIdx;
    }

    ImGui::Spacing();

    // Controls
    ImGui::Text("CONTROLS");
    ImGui::Separator();
    ImGui::SliderFloat("Speed", &params.simSpeed, 0.01f, 100.0f, "%.2fx");
    ImGui::Checkbox("Paused", &params.paused);
    ImGui::Checkbox("Show Grid", &params.showGrid);
    ImGui::Checkbox("Wireframe", &params.wireframe);
    ImGui::Checkbox("Show Equations", &params.showEquations);

    ImGui::Spacing();
    ImGui::Separator();

    // Simulation-specific parameters and readouts
    switch (params.activeSimulation) {
    case rendering::SimulationType::GPS_TIME_DRIFT: {
        ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "GPS SATELLITE TIME DRIFT");
        ImGui::Spacing();

        ImGui::SliderFloat("Altitude (km)", &params.gpsAltitude, 200.0f, 50000.0f);
        ImGui::SliderFloat("Velocity (km/s)", &params.gpsVelocity, 1.0f, 10.0f);

        ImGui::Spacing();
        ImGui::Text("RESULTS:");
        ImGui::BulletText("SR drift:  %.3f us/day (slower)", gps.sr_daily_us);
        ImGui::BulletText("GR drift:  %.3f us/day (faster)", gps.gr_daily_us);
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.5f, 1.0f),
            "Net drift: %.3f us/day", gps.daily_drift_us);

        float simTimeDays = params.simTime / 86400.0f;
        double accDrift = physics::GPSRelativity::accumulated_drift(params.simTime, gps);
        ImGui::Text("Sim Time: %.2f days", simTimeDays);
        ImGui::Text("Accumulated: %.3f us", accDrift * 1e6);
        ImGui::Text("Position Error: %.1f m",
            physics::GPSRelativity::position_error(params.simTime, gps));

        if (params.showEquations) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.3f, 1.0f), "EQUATIONS:");
            ImGui::TextWrapped("SR: df/f = -v^2/(2c^2)");
            ImGui::TextWrapped("GR: df/f = (Phi_sat - Phi_ground)/c^2");
            ImGui::TextWrapped("Phi = -GM/r");
        }
        break;
    }

    case rendering::SimulationType::BLACK_HOLE: {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.2f, 1.0f), "SCHWARZSCHILD BLACK HOLE");
        ImGui::Spacing();

        ImGui::SliderFloat("Mass (M_sun)", &params.bhMass, 1.0f, 100.0f);
        ImGui::SliderFloat("Impact (r_s)", &params.bhImpactParam, 1.5f, 20.0f);

        double rs = physics::schwarzschild_radius(params.bhMass * physics::M_SUN);
        ImGui::Text("r_s = %.1f m (%.2e km)", rs, rs / 1000.0);

        physics::SchwarzschildMetric bh(params.bhMass * physics::M_SUN);
        double deflect = bh.weak_deflection(params.bhImpactParam * rs);
        ImGui::Text("Light deflection: %.4f rad", deflect);
        ImGui::Text("  = %.2f arcsec", deflect * physics::ARCSEC_PER_RAD);

        if (params.showEquations) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.3f, 1.0f), "EQUATIONS:");
            ImGui::TextWrapped("r_s = 2GM/c^2");
            ImGui::TextWrapped("ds^2 = -(1-r_s/r)dt^2 + dr^2/(1-r_s/r) + r^2 dOmega^2");
            ImGui::TextWrapped("d(phi) = 4GM/(c^2 * b)");
        }
        break;
    }

    case rendering::SimulationType::TWIN_PARADOX: {
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "TWIN PARADOX");
        ImGui::Spacing();

        ImGui::SliderFloat("v / c", &params.twinVelocity, 0.01f, 0.999f);
        ImGui::SliderFloat("Distance (ly)", &params.twinDistance, 0.1f, 100.0f);

        double gamma = physics::LorentzTransform::gamma(params.twinVelocity * physics::C);
        ImGui::Text("Lorentz gamma: %.4f", gamma);
        ImGui::Text("Length contraction: %.4f", 1.0 / gamma);

        ImGui::BulletText("Earth time:    %.2f years", twins.earth_time / physics::SECONDS_PER_YEAR);
        ImGui::BulletText("Traveler time: %.2f years", twins.traveler_time / physics::SECONDS_PER_YEAR);
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f),
            "Time ratio: %.4f", twins.time_ratio);

        if (params.showEquations) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.3f, 1.0f), "EQUATIONS:");
            ImGui::TextWrapped("gamma = 1/sqrt(1 - v^2/c^2)");
            ImGui::TextWrapped("dt' = gamma * dt (time dilation)");
            ImGui::TextWrapped("L' = L / gamma (length contraction)");
        }
        break;
    }

    case rendering::SimulationType::MERCURY_PRECESSION: {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "MERCURY PERIHELION PRECESSION");
        ImGui::Spacing();

        ImGui::SliderInt("Orbits", &params.mercuryOrbits, 1, 100);
        ImGui::SliderFloat("Zoom", &params.mercuryZoom, 0.1f, 5.0f);

        ImGui::Text("GR precession (analytical):");
        ImGui::BulletText("%.6f arcsec/orbit", mercury_prec.precession_per_orbit_arcsec);
        ImGui::BulletText("%.2f arcsec/century", mercury_prec.precession_per_century_arcsec);
        ImGui::Text("Orbits/century: %.0f", mercury_prec.orbits_per_century);

        if (mercuryMeasuredPrec > 0) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.5f, 1.0f),
                "Measured (numerical): %.6f arcsec/orbit",
                mercuryMeasuredPrec * physics::ARCSEC_PER_RAD);
        }

        if (params.showEquations) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.3f, 1.0f), "EQUATIONS:");
            ImGui::TextWrapped("dw = 6*pi*GM / (a*(1-e^2)*c^2)  per orbit");
            ImGui::TextWrapped("GR correction: +3GM*L^2 / (c^2*r^4)");
        }
        break;
    }
    }

    ImGui::End();

    // Camera info window
    ImGui::SetNextWindowPos(ImVec2(10, (float)SCR_HEIGHT - 80), ImGuiCond_FirstUseEver);
    ImGui::Begin("Navigation", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::Text("Click + drag: rotate camera");
    ImGui::Text("Scroll: zoom | WASD: move");
    ImGui::End();
}

// =============================================================================
// Main
// =============================================================================

int main(int argc, char* argv[]) {
    // Check for validation mode
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--validate") {
            return run_validation();
        }
    }

    // ======================== GLFW Init ========================
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
        "Relativity 3D Simulation Engine — Einstein's Proof", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    // ======================== GLAD Init ========================
    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(2.0f);

    // ======================== ImGui Init ========================
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Dark theme with custom colors
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding  = 4.0f;
    style.GrabRounding   = 4.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.12f, 0.94f);
    style.Colors[ImGuiCol_TitleBg]  = ImVec4(0.08f, 0.08f, 0.20f, 1.00f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.12f, 0.30f, 1.00f);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // ======================== Shaders ========================
    rendering::Shader basicShader, gridShader;
    // Try loading from files, fallback to embedded
    if (!basicShader.loadFromFiles("shaders/basic.vert", "shaders/basic.frag")) {
        basicShader.loadFromSource(basicVertSrc, basicFragSrc);
    }
    if (!gridShader.loadFromFiles("shaders/grid.vert", "shaders/grid.frag")) {
        gridShader.loadFromSource(gridVertSrc, gridFragSrc);
    }

    // ======================== Meshes ========================

    // Shared meshes
    auto spacetimeGrid = rendering::generateGrid(40.0f, 80, glm::vec3(0.1f, 0.2f, 0.5f));
    auto axes = rendering::generateAxes(5.0f);

    // GPS sim meshes
    auto earth = rendering::generateSphere(2.0f, 48, 24, glm::vec3(0.15f, 0.4f, 0.8f));
    auto gpsSatellite = rendering::generateSphere(0.15f, 16, 8, glm::vec3(1.0f, 0.8f, 0.2f));
    auto gpsOrbit = rendering::generateOrbitRing(4.5f, 128, glm::vec3(0.3f, 0.7f, 1.0f));

    // Black hole sim meshes
    auto eventHorizon = rendering::generateEventHorizon(1.0f, 48, 24);
    auto bhGrid = rendering::generateGrid(40.0f, 80, glm::vec3(0.1f, 0.2f, 0.5f));

    // Twin paradox meshes
    auto twinEarth = rendering::generateSphere(0.3f, 24, 12, glm::vec3(0.2f, 0.5f, 1.0f));
    auto twinShip  = rendering::generateSphere(0.15f, 16, 8,  glm::vec3(1.0f, 0.4f, 0.2f));

    // Mercury sim meshes
    auto sun = rendering::generateSphere(1.5f, 48, 24, glm::vec3(1.0f, 0.85f, 0.3f));
    auto mercury = rendering::generateSphere(0.2f, 24, 12, glm::vec3(0.7f, 0.5f, 0.4f));

    // Pre-create deformed grids (NOT in the render loop — avoids GPU memory leak)
    auto gpsGrid = rendering::generateGrid(40.0f, 80, glm::vec3(0.1f, 0.2f, 0.5f));
    rendering::deformGridByCurvature(gpsGrid, glm::vec3(0.0f), 1.0f, 5.0f);

    auto solarGrid = rendering::generateGrid(40.0f, 80, glm::vec3(0.1f, 0.2f, 0.5f));
    rendering::deformGridByCurvature(solarGrid, glm::vec3(0.0f), 1.2f, 6.0f);

    // Pre-allocate twin paradox trail meshes
    rendering::Mesh twinTrailMesh, earthTrailMesh;
    const int TRAIL_STEPS = 300;
    twinTrailMesh.drawMode = GL_LINE_STRIP;
    earthTrailMesh.drawMode = GL_LINE_STRIP;
    twinTrailMesh.vertices.resize(TRAIL_STEPS);
    earthTrailMesh.vertices.resize(TRAIL_STEPS);

    // GPS clock spheres
    auto groundClock = rendering::generateSphere(0.12f, 16, 8, glm::vec3(0.2f, 1.0f, 0.4f));
    auto satClock    = rendering::generateSphere(0.12f, 16, 8, glm::vec3(1.0f, 0.3f, 0.3f));

    // Setup all meshes
    spacetimeGrid.setup();
    gpsGrid.setup();
    solarGrid.setup();
    axes.setup();
    earth.setup();
    gpsSatellite.setup();
    gpsOrbit.setup();
    groundClock.setup();
    satClock.setup();
    eventHorizon.setup();
    bhGrid.setup();
    twinEarth.setup();
    twinShip.setup();
    twinTrailMesh.setup();
    earthTrailMesh.setup();
    sun.setup();
    mercury.setup();

    // Orbit path meshes (generated dynamically on param change)
    rendering::Mesh newtonOrbitMesh, grOrbitMesh;
    rendering::Mesh photonPathMesh;
    bool mercuryOrbitsGenerated = false;
    bool photonPathGenerated = false;
    int lastMercuryOrbits = 0;
    float lastBHMass = 0, lastBHImpact = 0;

    // Camera setup
    camera.mode = rendering::CameraMode::ORBIT;
    camera.setOrbitTarget(glm::vec3(0.0f), 25.0f);

    // ======================== Physics Init ========================
    physics::GPSResult gpsResult = physics::GPSRelativity::calculate_standard();
    physics::LorentzTransform::TwinParadoxResult twinResult{};
    physics::PrecessionResult mercuryPrec = physics::OrbitalMechanics::mercury_precession();
    double mercuryMeasuredPrec = 0.0;

    std::cout << "\n=== RELATIVITY 3D SIMULATION ENGINE ===\n";
    std::cout << "Press 1-4 or use the GUI to switch simulations\n";
    std::cout << "Click + drag to rotate camera\n";
    std::cout << "Scroll to zoom | WASD to move\n\n";

    // ======================== Render Loop ========================
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // Keyboard shortcuts for switching sims
        if (!ImGui::GetIO().WantCaptureKeyboard) {
            if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
                params.activeSimulation = rendering::SimulationType::GPS_TIME_DRIFT;
            if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
                params.activeSimulation = rendering::SimulationType::BLACK_HOLE;
            if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
                params.activeSimulation = rendering::SimulationType::TWIN_PARADOX;
            if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
                params.activeSimulation = rendering::SimulationType::MERCURY_PRECESSION;
            if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS)
                params.paused = !params.paused;
        }

        // Update simulation time
        if (!params.paused)
            params.simTime += deltaTime * params.simSpeed;

        // ======================== Physics Update ========================

        // GPS
        gpsResult = physics::GPSRelativity::calculate(
            params.gpsAltitude * 1000.0, params.gpsVelocity * 1000.0);

        // Twin Paradox
        twinResult = physics::LorentzTransform::twin_paradox(
            params.twinDistance * 9.461e15,  // light-years to meters
            params.twinVelocity * physics::C);

        // Mercury precession (regenerate orbits if params changed)
        mercuryPrec = physics::OrbitalMechanics::mercury_precession();

        if (!mercuryOrbitsGenerated || lastMercuryOrbits != params.mercuryOrbits) {
            // Generate Newtonian orbit
            auto newtonPath = physics::OrbitalMechanics::integrate_orbit(
                physics::GM_SUN, physics::MERCURY_SEMI_MAJOR,
                physics::MERCURY_ECCENTRICITY,
                params.mercuryOrbits, 2000, false);

            // Generate GR orbit
            auto grPath = physics::OrbitalMechanics::integrate_orbit(
                physics::GM_SUN, physics::MERCURY_SEMI_MAJOR,
                physics::MERCURY_ECCENTRICITY,
                params.mercuryOrbits, 2000, true);

            // Measure numerical precession from GR orbit
            auto periAngles = physics::OrbitalMechanics::find_perihelion_angles(grPath);
            mercuryMeasuredPrec = physics::OrbitalMechanics::measured_precession_per_orbit(periAngles);

            // Convert to renderable paths
            float scale = params.mercuryZoom / (float)physics::MERCURY_SEMI_MAJOR * 8.0f;
            std::vector<glm::vec3> newtonPts, grPts;
            for (auto& pt : newtonPath) {
                newtonPts.push_back(glm::vec3((float)pt.x * scale, 0.0f, (float)pt.y * scale));
            }
            for (auto& pt : grPath) {
                grPts.push_back(glm::vec3((float)pt.x * scale, 0.0f, (float)pt.y * scale));
            }

            newtonOrbitMesh = rendering::generateLinePath(newtonPts, glm::vec3(0.5f, 0.5f, 0.5f));
            grOrbitMesh = rendering::generateLinePath(grPts, glm::vec3(1.0f, 0.85f, 0.2f));
            newtonOrbitMesh.setup();
            grOrbitMesh.setup();

            mercuryOrbitsGenerated = true;
            lastMercuryOrbits = params.mercuryOrbits;
        }

        // Black hole photon paths (regenerate if params changed)
        if (!photonPathGenerated || lastBHMass != params.bhMass || lastBHImpact != params.bhImpactParam) {
            physics::SchwarzschildMetric bh(params.bhMass * physics::M_SUN);
            double rs = bh.rs();

            // Deform the black hole grid
            rendering::deformGridByCurvature(bhGrid, glm::vec3(0.0f), 1.5f, 8.0f);
            bhGrid.updateVertexData();

            // Trace multiple photon geodesics at different impact parameters
            std::vector<glm::vec3> allPhotonPoints;
            std::vector<glm::vec3> allPhotonColors;

            for (int i = -3; i <= 3; ++i) {
                double b = (params.bhImpactParam + i * 0.5) * rs;
                auto geodesic = bh.trace_photon(50.0 * rs, b, 3000, 0.02);

                // Color: red for captured, green for deflected
                bool captured = (!geodesic.empty() && geodesic.back().r <= rs * 1.1);
                glm::vec3 color = captured ?
                    glm::vec3(1.0f, 0.2f, 0.1f) :
                    glm::vec3(0.2f, 1.0f, 0.4f);

                for (auto& pt : geodesic) {
                    float visScale = 1.0f / (float)rs;
                    allPhotonPoints.push_back(glm::vec3(
                        (float)pt.x * visScale,
                        0.05f, // Slightly above grid
                        (float)pt.y * visScale));
                    allPhotonColors.push_back(color);
                }
                // Add a gap between paths
                if (i < 3 && !geodesic.empty()) {
                    allPhotonPoints.push_back(allPhotonPoints.back());
                    allPhotonColors.push_back(glm::vec3(0.0f)); // invisible gap
                }
            }

            photonPathMesh = rendering::generateColoredLinePath(allPhotonPoints, allPhotonColors);
            photonPathMesh.setup();
            photonPathGenerated = true;
            lastBHMass = params.bhMass;
            lastBHImpact = params.bhImpactParam;
        }

        // ======================== Render ========================
        glClearColor(0.02f, 0.02f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (params.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        else glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        float aspect = (float)fbWidth / (float)fbHeight;
        glm::mat4 view_mat = camera.getViewMatrix();
        glm::mat4 proj_mat = camera.getProjectionMatrix(aspect);
        glm::mat4 model_mat = glm::mat4(1.0f);

        // Basic shader setup
        basicShader.use();
        basicShader.setMat4("view", glm::value_ptr(view_mat));
        basicShader.setMat4("projection", glm::value_ptr(proj_mat));
        basicShader.setVec3("lightPos", 30.0f, 20.0f, 30.0f);
        basicShader.setVec3("lightColor", 1.0f, 0.98f, 0.95f);
        basicShader.setVec3("viewPos", camera.position.x, camera.position.y, camera.position.z);
        basicShader.setFloat("ambientStrength", 0.15f);
        basicShader.setFloat("specularStrength", 0.5f);
        basicShader.setFloat("emissionStrength", 0.0f);

        switch (params.activeSimulation) {
        // ======================== GPS Simulation ========================
        case rendering::SimulationType::GPS_TIME_DRIFT: {
            // Earth
            model_mat = glm::mat4(1.0f);
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            basicShader.setFloat("emissionStrength", 0.1f);
            earth.draw();

            // GPS Orbit ring
            basicShader.setFloat("emissionStrength", 0.4f);
            gpsOrbit.draw();

            // GPS Satellite (orbiting)
            float satAngle = params.simTime * 0.3f;
            glm::vec3 satPos(4.5f * cosf(satAngle), 0.0f, 4.5f * sinf(satAngle));
            model_mat = glm::translate(glm::mat4(1.0f), satPos);
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            basicShader.setFloat("emissionStrength", 0.6f);
            gpsSatellite.draw();

            // Ground clock (green, pulsing on Earth surface)
            {
                float groundPulse = 0.8f + 0.2f * sinf(params.simTime * 2.0f);
                model_mat = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 2.15f, 0.0f));
                model_mat = glm::scale(model_mat, glm::vec3(groundPulse));
                basicShader.setMat4("model", glm::value_ptr(model_mat));
                basicShader.setFloat("emissionStrength", 0.9f);
                groundClock.draw();
            }

            // Satellite clock (red, pulsing slightly faster due to GR > SR)
            {
                float satPulseRate = 2.0f * (1.0f + (float)gpsResult.total_fraction * 1e5f);
                float satPulse = 0.8f + 0.2f * sinf(params.simTime * satPulseRate);
                model_mat = glm::translate(glm::mat4(1.0f), satPos + glm::vec3(0.0f, 0.3f, 0.0f));
                model_mat = glm::scale(model_mat, glm::vec3(satPulse));
                basicShader.setMat4("model", glm::value_ptr(model_mat));
                basicShader.setFloat("emissionStrength", 0.9f);
                satClock.draw();
            }

            // Spacetime grid (pre-created, no per-frame allocation)
            if (params.showGrid) {
                model_mat = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -5.0f, 0.0f));
                gridShader.use();
                gridShader.setMat4("model", glm::value_ptr(model_mat));
                gridShader.setMat4("view", glm::value_ptr(view_mat));
                gridShader.setMat4("projection", glm::value_ptr(proj_mat));
                gridShader.setVec3("lightPos", 30.0f, 20.0f, 30.0f);
                gridShader.setVec3("lightColor", 1.0f, 0.98f, 0.95f);
                gridShader.setVec3("viewPos", camera.position.x, camera.position.y, camera.position.z);
                gridShader.setFloat("gridLineWidth", 0.015f);
                gridShader.setFloat("gridSpacing", 0.05f);
                gpsGrid.draw();
            }
            break;
        }

        // ======================== Black Hole Simulation ========================
        case rendering::SimulationType::BLACK_HOLE: {
            // Event Horizon
            model_mat = glm::mat4(1.0f);
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            basicShader.setFloat("emissionStrength", 0.02f);
            eventHorizon.draw();

            // Photon paths
            basicShader.setFloat("emissionStrength", 0.8f);
            photonPathMesh.draw();

            // Spacetime grid
            if (params.showGrid) {
                model_mat = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -3.0f, 0.0f));
                gridShader.use();
                gridShader.setMat4("model", glm::value_ptr(model_mat));
                gridShader.setMat4("view", glm::value_ptr(view_mat));
                gridShader.setMat4("projection", glm::value_ptr(proj_mat));
                gridShader.setVec3("lightPos", 30.0f, 20.0f, 30.0f);
                gridShader.setVec3("lightColor", 1.0f, 0.98f, 0.95f);
                gridShader.setVec3("viewPos", camera.position.x, camera.position.y, camera.position.z);
                gridShader.setFloat("gridLineWidth", 0.015f);
                gridShader.setFloat("gridSpacing", 0.05f);
                bhGrid.draw();
            }
            break;
        }

        // ======================== Twin Paradox Simulation ========================
        case rendering::SimulationType::TWIN_PARADOX: {
            // Stationary twin (Earth)
            model_mat = glm::translate(glm::mat4(1.0f), glm::vec3(-3.0f, 0.0f, 0.0f));
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            basicShader.setFloat("emissionStrength", 0.2f);
            twinEarth.draw();

            // Traveling twin — bounces back and forth
            float journeyFrac = std::fmod(params.simTime * 0.2f, 2.0f); // 0→1→2 cycle
            float travelX;
            if (journeyFrac < 1.0f) {
                travelX = -3.0f + journeyFrac * 10.0f; // Outbound
            } else {
                travelX = 7.0f - (journeyFrac - 1.0f) * 10.0f; // Return
            }
            model_mat = glm::translate(glm::mat4(1.0f), glm::vec3(travelX, 0.0f, 0.0f));
            // Length contraction along direction of travel
            float gamma_f = (float)physics::LorentzTransform::gamma(params.twinVelocity * physics::C);
            model_mat = glm::scale(model_mat, glm::vec3(1.0f / gamma_f, 1.0f, 1.0f));
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            basicShader.setFloat("emissionStrength", 0.6f);
            twinShip.draw();

            // Update world-line trails (reuse pre-allocated mesh, no GPU alloc)
            {
                float maxVisTime = std::min(params.simTime, 30.0f); // Cap visible time
                for (int i = 0; i < TRAIL_STEPS; ++i) {
                    float t = (float)i / TRAIL_STEPS * maxVisTime;
                    float frac = std::fmod(t * 0.2f, 2.0f);
                    float x = (frac < 1.0f) ? (-3.0f + frac * 10.0f) : (7.0f - (frac - 1.0f) * 10.0f);
                    float properT = t / gamma_f;
                    float intensity = (float)i / TRAIL_STEPS;

                    twinTrailMesh.vertices[i].position = glm::vec3(x, properT * 0.3f, 0.0f);
                    twinTrailMesh.vertices[i].color = glm::vec3(intensity, 0.3f, 0.2f * (1.0f - intensity));
                    twinTrailMesh.vertices[i].normal = glm::vec3(0, 1, 0);

                    earthTrailMesh.vertices[i].position = glm::vec3(-3.0f, t * 0.3f, 0.0f);
                    earthTrailMesh.vertices[i].color = glm::vec3(0.2f, 0.6f, 1.0f);
                    earthTrailMesh.vertices[i].normal = glm::vec3(0, 1, 0);
                }
                twinTrailMesh.updateVertexData();
                earthTrailMesh.updateVertexData();

                model_mat = glm::mat4(1.0f);
                basicShader.setMat4("model", glm::value_ptr(model_mat));
                basicShader.setFloat("emissionStrength", 0.6f);
                twinTrailMesh.draw();
                basicShader.setFloat("emissionStrength", 0.5f);
                earthTrailMesh.draw();
            }

            // Flat spacetime grid (pre-created)
            if (params.showGrid) {
                model_mat = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -2.0f, 0.0f));
                gridShader.use();
                gridShader.setMat4("model", glm::value_ptr(model_mat));
                gridShader.setMat4("view", glm::value_ptr(view_mat));
                gridShader.setMat4("projection", glm::value_ptr(proj_mat));
                gridShader.setVec3("lightPos", 30.0f, 20.0f, 30.0f);
                gridShader.setVec3("lightColor", 1.0f, 0.98f, 0.95f);
                gridShader.setVec3("viewPos", camera.position.x, camera.position.y, camera.position.z);
                gridShader.setFloat("gridLineWidth", 0.015f);
                gridShader.setFloat("gridSpacing", 0.05f);
                spacetimeGrid.draw();
            }
            break;
        }

        // ======================== Mercury Precession Simulation ========================
        case rendering::SimulationType::MERCURY_PRECESSION: {
            // Sun
            model_mat = glm::mat4(1.0f);
            basicShader.setFloat("emissionStrength", 0.8f);
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            sun.draw();

            // Mercury position on GR orbit
            basicShader.setFloat("emissionStrength", 0.2f);

            // Newtonian orbit (white/gray)
            model_mat = glm::mat4(1.0f);
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            basicShader.setFloat("emissionStrength", 0.3f);
            newtonOrbitMesh.draw();

            // GR orbit (gold)
            basicShader.setFloat("emissionStrength", 0.6f);
            grOrbitMesh.draw();

            // Mercury on GR orbit — smooth animation
            if (!grOrbitMesh.vertices.empty()) {
                size_t nVerts = grOrbitMesh.vertices.size();
                float progress = std::fmod(params.simTime * 30.0f, (float)nVerts);
                int idx = (int)progress % (int)nVerts;
                glm::vec3 pos = grOrbitMesh.vertices[idx].position;
                model_mat = glm::translate(glm::mat4(1.0f), pos);
                basicShader.setMat4("model", glm::value_ptr(model_mat));
                basicShader.setFloat("emissionStrength", 0.4f);
                mercury.draw();
            }

            // Spacetime grid under the sun (pre-created, no per-frame alloc)
            if (params.showGrid) {
                model_mat = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -3.0f, 0.0f));
                gridShader.use();
                gridShader.setMat4("model", glm::value_ptr(model_mat));
                gridShader.setMat4("view", glm::value_ptr(view_mat));
                gridShader.setMat4("projection", glm::value_ptr(proj_mat));
                gridShader.setVec3("lightPos", 0.0f, 20.0f, 0.0f);
                gridShader.setVec3("lightColor", 1.0f, 0.9f, 0.7f);
                gridShader.setVec3("viewPos", camera.position.x, camera.position.y, camera.position.z);
                gridShader.setFloat("gridLineWidth", 0.015f);
                gridShader.setFloat("gridSpacing", 0.05f);
                solarGrid.draw();
            }
            break;
        }
        }

        // Axes
        if (params.showAxes) {
            basicShader.use();
            model_mat = glm::mat4(1.0f);
            basicShader.setMat4("model", glm::value_ptr(model_mat));
            basicShader.setFloat("emissionStrength", 0.9f);
            axes.draw();
        }

        // ======================== ImGui ========================
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        renderHUD(gpsResult, twinResult, mercuryPrec, mercuryMeasuredPrec);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
