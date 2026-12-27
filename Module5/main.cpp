//============================================================================
//	Johns Hopkins University Whiting School of Engineering
//	605.667  Computer Graphics
//	Instructor:	Kathryn Moormann
//
//	Author:  David W. Nesbitt (modified by Kat Moormann 09/23/2025)
//	File:    Module5/main.cpp
//	Purpose: OpenGL and SDL program to draw a simple 3D animation with
//          collision detection. The scene contains moving spheres inside
//          a fixed, cube enclosure. A simple scene graph is used to define the
//          scene. Transform nodes, geometry nodes, and presentation nodes
//          are used.
//
//  Modified Sunday December 27th 2026 - Kat Moormann
//============================================================================

#include "filesystem_support/file_locator.hpp"
#include "geometry/geometry.hpp"
#include "scene/graphics.hpp"
#include "scene/scene.hpp"

#include "Module5/lighting_shader_node.hpp"
#include "Module5/unit_square_node.hpp"
#include "Module5/unit_sphere_node.hpp"
#include "Module5/ball_transform.hpp"

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

#include <SDL.h>

namespace cg
{

    // C-style variadic function accepting a format string and a zero or more additional arguments
    void logmsg(const char *message, ...)
    {
        // static local pointer: initialized once and persists between calls
        static std::FILE *lfile = nullptr;

        // Open the file only if it has not been opened
        if (lfile == nullptr)
        {
            // "w" creates or truncates the file
            // Returns FILE* on success or nullptr on failure
            lfile = std::fopen("Module5.log", "w");

            if (lfile == nullptr)
            {
                return;
            }
        }

        // Declare the variable argument traversal object
        std::va_list arg;

        // Initialize access to arguments following message
        va_start(arg, message);

        // Write formatted output to the file
        // Returns character count or a negative error value
        std::vfprintf(lfile, message, arg);

        // Append a single newline character
        std::putc('\n', lfile);

        // Flush pending output from the library buffer
        std::fflush(lfile);

        // Clean up the variable argument list
        va_end(arg);
    }
} // namespace cg

// Simple Direct Media Layer (SDL)
// g_sdl_window will be used to intialize SDL_CreateWindow()
SDL_Window *g_sdl_window = nullptr; // Application Window
/**
 * An OpenGL context maintatins the state and resources necessary for performing
 * OpenGL rendering, including textures, shaders, buffers and rendering settings
 */
SDL_GLContext g_gl_context; // Declaring an open GL rendering context
constexpr int32_t DRAWS_PER_SECOND = 72;
constexpr int32_t DRAW_INTERVAL_MILLIS = static_cast<int32_t>(1000.0 / static_cast<double>(DRAWS_PER_SECOND));

// Root of the scene graph
std::shared_ptr<cg::SceneNode> g_scene_root;

cg::SceneState g_scene_state;

std::vector<std::shared_ptr<cg::BallTransform>> g_balls;
