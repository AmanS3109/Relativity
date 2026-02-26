cmake_minimum_required(VERSION 3.20)
project(RelativitySim VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# =============================================================================
# Options
# =============================================================================
option(ENABLE_CUDA "Enable CUDA GPU acceleration" OFF)

# =============================================================================
# Dependencies via FetchContent
# =============================================================================
include(FetchContent)

# GLFW - Windowing
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLM - Math library
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glm)

# Dear ImGui - GUI
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.8
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(imgui)

# GLAD - OpenGL loader (we'll generate it locally)
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG        v2.0.8
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glad)

# Generate GLAD for OpenGL 3.3 Core
add_subdirectory("${glad_SOURCE_DIR}/cmake" glad_cmake)
glad_add_library(glad_gl_core_33 STATIC REPRODUCIBLE API gl:core=3.3)

# =============================================================================
# ImGui library (build as static lib from fetched sources)
# =============================================================================
add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_lib PUBLIC glfw glad_gl_core_33)

# =============================================================================
# Main executable
# =============================================================================
add_executable(RelativitySim
    src/main.cpp
)

target_include_directories(RelativitySim PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(RelativitySim PRIVATE
    glfw
    glad_gl_core_33
    glm::glm
    imgui_lib
)

# Windows-specific: hide console in Release builds
if(WIN32)
    set_target_properties(RelativitySim PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>
    )
    # Keep console visible for Debug builds
endif()

# =============================================================================
# Copy shaders to build directory
# =============================================================================
add_custom_command(TARGET RelativitySim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:RelativitySim>/shaders
    COMMENT "Copying shaders to build directory..."
)

# =============================================================================
# CUDA (optional)
# =============================================================================
if(ENABLE_CUDA)
    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)

    # Add CUDA source files if they exist
    if(EXISTS "${CMAKE_SOURCE_DIR}/cuda")
        file(GLOB CUDA_SOURCES "cuda/*.cu")
        if(CUDA_SOURCES)
            target_sources(RelativitySim PRIVATE ${CUDA_SOURCES})
            target_link_libraries(RelativitySim PRIVATE CUDA::cudart)
            target_compile_definitions(RelativitySim PRIVATE HAS_CUDA=1)
            message(STATUS "CUDA support enabled")
        endif()
    endif()
endif()

# =============================================================================
# Info
# =============================================================================
message(STATUS "=== Relativity 3D Simulation Engine ===")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "CUDA: ${ENABLE_CUDA}")
