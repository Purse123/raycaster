#include "renderer/renderer_factory.hpp"
#include "map/map.hpp"
#include "player/player.hpp"

#include <raylib.h>
#include <chrono>
#include <iostream>

using namespace game;

namespace {
  // sync continuous key flags from raylib each frame
  void sync_keyboard(PlayerController& controller) {
    auto sync = [&](int raylib_key, char controller_key) {
  
      if (IsKeyDown(raylib_key)) controller.key_pressed(controller_key);
      else controller.key_released(controller_key);
    };

    sync(KEY_W, 'w');
    sync(KEY_S, 's');
    sync(KEY_A, 'a');
    sync(KEY_D, 'd');
    sync(KEY_LEFT, static_cast<char>(0x25));
    sync(KEY_RIGHT, static_cast<char>(0x27));
  }
}
int main() {
  std::cout << "=========================================\n";
  std::cout << "         BrutalPi33OnИзраил 3D\n";
  std::cout << "=========================================\n";
  std::cout << "[INFO] Renderer backend: " << RendererFactory::get_backend_name() << "\n";

  RendererConfig config;
  config.screen_width = 1280;
  config.screen_height = 800;
  // config.ceiling_color   {120, 65, 38, 255};
  // config.floor_color     {40, 40, 40, 255};
  // config.wall_color_near {220, 220, 220, 255};
  // config.wall_color_far  {80, 80, 120, 255};
  // config.max_depth = 20.0;
  // config.window_title = "BrutalPi33OnИзраил 3D";

  // renderer
  std::unique_ptr<Renderer> renderer = RendererFactory::create();
  if(!renderer) {
    std::cerr << "[ERROR] failed to create renderer\n";
    return 1;
  }

  renderer->set_config(config);
  if (!renderer->initialize()) {
    std::cerr << "[ERROR] Failed to initialize renderer!\n";
    return 1;
  }
    
  std::cout << "[INFO] Renderer initialized successfully!\n";
  std::cout << "[INFO] Backend: " << renderer->get_backend_name() << "\n\n";
  
  // LOAD MAP
  auto map_result = Map::load_from_file("assests/map/map.txt");
  if (!map_result) {
    std::cerr << "[ERROR] Failed to load map\n";
    return 1;
  }
  Map map = std::move(map_result.value());

  // player
  PlayerConfig player_config;
  player_config.move_speed = 3.0; // speed = unit/radian per second (multiply by dt)
  player_config.rot_speed = 2.5;
    
  Player player(player_config);
  auto spawn_result = player.spawn(map);
  if (!spawn_result) {
    std::cerr << "[ERROR] Failed to spawn player!\n";
    return 1;
  }

  std::cout << "[INFO] map Loaded: " << map.get_width() << "x" << map.get_height() << "\n"
	    << "[INFO] Player spawned at: (" << player.get_x() << ", " << player.get_y()
	    << ")\n"
	    << "[INFO] Controls: WASD to move, Arrow key to rotate, ESC to quit\n\n";

  PlayerController controller(player);
  controller.set_config(player_config);
  
  // GAME LOOP
  bool running = true;
  using Clock = std::chrono::high_resolution_clock;
  auto last_time = Clock::now();

  while (running && !renderer->should_close()) {
    auto current_time = Clock::now();
    double delta_time = std::chrono::duration<double>(current_time - last_time).count();
    last_time = current_time;
    // Cap dt
    if (delta_time > 0.05) delta_time = 0.05;

    
    renderer->poll_events();
    sync_keyboard(controller);
    
    controller.update(delta_time, map);
    
    renderer->render(map, player);
    renderer->present();
  }

  renderer->shutdown();
  std::cout << "Game exited successfully\n";

  return 0;
}
