#include "raylib_renderer.hpp"
#include "../renderer.hpp"
#include <iostream>

namespace game {
  bool RaylibRenderer::initialize() {
    if (initialized_) return true;
    
    InitWindow(config_.screen_width, config_.screen_height,
	       config_.window_title.c_str());
    if (!IsWindowReady()) {
      std::cerr << "Failed to initialize raylib window\n";
      return false;
    }

    SetTargetFPS(60);
    initialized_ = true;
    return true;
  }
  
  void RaylibRenderer::shutdown() {
    if (initialized_) {
      CloseWindow();
      initialized_ = false;
    }
  }
  
  void RaylibRenderer::clear() {
    ClearBackground(to_raylib_color(config_.ceiling_color));
  }
  
  bool RaylibRenderer::should_close() const {
    return WindowShouldClose();
  }
  
  void RaylibRenderer::set_config(const RendererConfig& config) {
    config_ = config;
  }
  
  void RaylibRenderer::render(const Map& map, const Player& player) {
    if (!initialized_) return;
    BeginDrawing();

    // ceiling and floor
    DrawRectangle(0, 0, config_.screen_width, config_.screen_height / 2,
		  to_raylib_color(config_.ceiling_color));
    DrawRectangle(0, config_.screen_height / 2, config_.screen_width,
		  config_.screen_height / 2, to_raylib_color(config_.floor_color));

    for (int x = 0; x < config_.screen_width; ++x) {
      auto ray = cast_ray(map, player, x,
				   config_.screen_width, config_.screen_height);
      
      auto color = calculate_wall_color(config_, ray,
							 config_.max_depth);
      DrawLine(x, ray.draw_start, x, ray.draw_end, to_raylib_color(color));
    }
    EndDrawing();
  }
  
  // raylib automatic handling
  void RaylibRenderer::present() {}
  void RaylibRenderer::poll_events() {}

}
