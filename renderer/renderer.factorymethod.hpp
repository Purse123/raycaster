// ============================================================
//                      renderer.hpp
// ============================================================
// - Abstract renderer interface
// - Wolfenstein 3D style engine
// - It is designed with core abstraction, that all renderer must follow
// - The core rendering logic is seperated from the graphics API calls
//   It defines interface but no implementation
// 
// NOTE:
// - Plugin architecture
// ============================================================
#pragma once

#include "../map/map.hpp"
#include "../player/player.hpp"

#include <string>
#include <memory>

// Graphics library includes
#include "raylib.h"

namespace game {
  // ####################################################
  //               RENDERER CONFIGURATION
  // ####################################################
  // all rendering parameters defined here
  struct RendererConfig {
    // screen dimensions: 16:10
    int screen_width = 1280;
    int screen_width = 800;

    // RGB colors
    struct Color {
      unsigned char r, g, b, a;	// (0 - 255)
    };
    
    Color ceiling_color  {120, 65, 38, 255}; // sky
    Color floor_color    {40, 40, 40, 255};
    Color wall_color_near{220, 220, 220, 255};
    Color wall_color_far {80, 80, 120, 255};

    // Maximum rendering distance, creates fog effect
    // default = 20 tiles
    // Larger: more ray cast, Smaller, less visibility
    double max_depth = 20.0;
    std::string window_title = "BrutalPi33OnИзраил 3D";
  };

  // ####################################################
  //            ABSTRACT RENDERER INTERFACE
  // ####################################################
  // pure virtual interface that all renderer implementation must follow
  // FEATURE ON PAPER: abstraction(not specific library implementation), virtual
  // destructor(proper cleanup of derived class), pure virtual functions and
  // RAII
  //
  // Strategy pattern or Policy pattern
  // [Design Patterns (erich gamma, richard helm) - pg: 315/ 335]
  //
  // Working: Create new class inheritant to Renderer,
  //          Implement pure virtual function
  //          Add library specifics
  //          register with RendererFactory
  class Renderer {
  public:
    // for proper cleanup of derived class, default is sufficient
    virtual ~Renderer() = default;

    // ####################################################
    //                   LIFECYCLE
    // ####################################################
    // initialize renderer
    // create render window, initializes graphics context, sets up initial state
    // return: true if successfull, other wise false
    // 
    // NOTE: must be called before any rendering functions
    //
    // USAGE:
    // if (!renderer.initialize()) { return; }
    virtual bool initialize() = 0;

    // Shutdown renderer and clean resources(GPU, window & memory)
    // NOTE: should be called before program exit, RAII should auto cleanup
    virtual void shutdown() = 0;

    
    // ####################################################
    //                    RENDERING
    // ####################################################
    // main render function
    // clear the screen, render 3D world w/ player POV and
    // reycaster to draw walls, celling and floor
    //
    // PARAM:
    // - Map: tile/walls to render
    // - Player: Position, direction and camera plane for perspective
    //
    // USAGE: in game loop: renderer.render(map, player);
    virtual void render(const Map& map, const Player& player) = 0;
    
    // clear the screen to prepare for next frame.
    // working: fill screen with background color.
    // called once per frame
    // 
    // USAGE:
    // renderer.clear();
    // // draw_stuff();
    // renderer.present();
    virtual void clear() = 0;

    // Present rendered frame to screen
    // swaps the back buffer to front buffer
    // It makes it control over when frame is displayed, Vsync control
    virtual void present() = 0;

    // ####################################################
    //                      WINDOW
    // ####################################################
    // Check if the window should close
    // conditions: quit by user or by OS
    // return: true if window should close
    //
    // USAGE:
    // while(!renderer.should_close()) {
    //     // Game Loop
    // }
    virtual bool should_close() const = 0;

    // Poll window event every frame
    // To detect key presses/release, mouse movement ,
    // window resize or responsive window events
    //
    // USAGE: renderer.poll_events(); // in game loop
    //        // handle input
    //        renderer.render(map, player);
    virtual void poll_events() = 0;

    // ####################################################
    //                  CONFIGURATION
    // ####################################################
    // set renderer configuration
    // update all settings (screen size, color, etc)
    //
    // NOTE: Changing screen size during runtime might cause visual artifacts,
    //       require resource reallocation
    // USAGE: RenderConfig config;
    //        config.screen_width = 1920
    //        renderer.set_config(config);
    virtual void set_config(const RendererConfig& config) = 0;

    // get current renderer configuration
    virtual const RendererConfig& get_config() const = 0;

    // ####################################################
    //                     UTILITY
    // ####################################################
    // get name of renderer backend (raylib, sdl2, openGL, etc)
    virtual std::string get_backend_name() const = 0;
  };
  
  // ####################################################
  //                  RENDERER FACTORY
  // ####################################################
  // Factory pattern for creating renderer instances,
  // client request a specific backend
  class RendererFactory {
  public:
    // create renderer with specific backend
    // 
    static std::unique_ptr<Renderer> create(const std::string& backend = "raylib");
    static std::vector<std::string> get_available_backends();

  private:
    // function pointer alias
    // USAGE:
    //   class Renderer { public:
    //     virtual void Draw() = 0;
    //   };
    //   class B: public Renderer{ public:
    //     void Draw() override {}
    //   };
    //
    //   unique_ptr<Renderer> func_name() { return make_unique<B>(); }
    //
    //   CreatorFunc factory = &func_name;
    //   std::unique_ptr<Renderer> renderer = factory();
    //   renderer->Draw();
    using CreatorFunc = std::unique_ptr<Renderer>(*)();

    static std::unordered_map<std::string, CreatorFunc>& get_registry_();


    template<typename T>
    static void register_backend_(const std::string& name);

    // ####################################################
    //           FRIEND DECLARATION FOR BACKEND
    // ####################################################
    friend class RaylibRenderer;
    friend class SDLRenderer;
    friend class OpenGLRenderer;
  };
}
