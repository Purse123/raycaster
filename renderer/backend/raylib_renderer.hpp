// Raylib specific implementation of abstract renderer interface
// Require Raylib library installed and linked
// Only compiled when USE_RAYLIB_RENDERER is defined.
#pragma once

#include <raylib.h>
#include "../raycaster.hpp"

namespace game {
  // No further inheritance, final keyword
  class RaylibRenderer final : public Renderer {
  public:
    // ####################################################
    //             CONSTRUCTOR & DESTRUCTOR
    // ####################################################
    // creates uninitialized renderer
    // Renderer is not usable until initialize,
    // call render() before initialize() is undefined behaviour
    RaylibRenderer() = default;
    ~RaylibRenderer() override { shutdown(); }
    
    // COPY CONSTRUCTOR DISABLED
    // RAII principle, Explicit ownership, not implicit sharing
    // If copy is needed copying intentionally, not accidental:
    // COPY CONSTRUCTOR DISABLED
    RaylibRenderer(const RaylibRenderer&) = delete; // RaylibRenderer r2 = r1 (disable)
    // COPY ASSIGNMENT DISABLED
    RaylibRenderer& operator=(const RaylibRenderer&) = delete; // r2 = r1 (disable)

    // ####################################################
    //         RENDERER INTERFACE IMPLEMENTATION
    // ####################################################
    // Initialize raylib renderer
    // - Init raylib library with InitWindow()
    // - Create render window & set initial state
    //
    // RETURN: true (successful), false (failed)
    // 
    // USAGE:
    //   if (!renderer.initialize()) {
    //       /*failed msg */ return 1;
    //   }
    //
    // NOTE:
    //   - Must be called before any rendering function
    //   - Call only once at game startup
    bool initialize() override;

    // Shutdown the renderer
    // close render window, release alloc resource and marks uninit
    // called automatically in destructor, explicit early cleanup
    void shutdown() override;

    // draw entire 3D scene, called every frame
    // render 3D (walls, ceiling and floor) with raycasting
    // all drawing is done at back buffer
    void render(const Map& map, const Player& player) override;

    // clear the screen, to prepare for next frame
    // clear back buffer with background color
    // called once per frame
    // USAGE:
    //   renderer.clear();
    //   /* draw */
    //   renderer.present();
    void clear() override;

    // show rendered frame to screen, call once per frame
    // swap back buffer to the front buffer
    // helps with double buffering, vsync control
    void present() override;

    // check if window should close
    // check using raylib's WindowShouldClose()
    // USAGE: while (!renderer.should_close()) { // game loop }
    bool should_close() const override;

    // polls window event
    // Process all pending window events via PollInputEvent()
    void poll_events() override;

    // set renderer configuration, update settings
    // USAGE:
    //   RendererConfig config;
    //   config.screen_width = 1920;
    //   renderer.set_config(config);
    void set_config(const RendererConfig& config) override;

    // ####################################################
    //                   GETTERS
    // ####################################################
    const RendererConfig& get_config() const override { return config_; }
    std::string get_backend_name() const override { return "raylib"; }

  private:
    RendererConfig config_;
    bool initialized_ = false;

    static Color to_raylib_color(const RendererConfig::Color& color) {
      return { color.r, color.g, color.b, color.a };
    }
  };
}
