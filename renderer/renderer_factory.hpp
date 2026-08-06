// ============================================================
//                   renderer_factory.hpp
// ============================================================
// compile time renderer factory
// - selects renderer backend at compile time using preprocessor directives.
// - curretly available:
//   1. USE_RAYLIB_RENDERER (default),
//   2. USE_SDL_RENDERER,
//   3. USE_OPENGL_RENDERER
// ============================================================

#pragma once

#include "renderer.hpp"
#include <memory>
#include <string>

// default to raylib backend
#ifndef USE_RAYLIB_RENDERER
#ifndef USE_SDL_RENDERER
#ifndef USE_OPENGL_RENDERER
  #define USE_RAYLIB_RENDERER
#endif
#endif
#endif

// include selected backend's header and libraries
#if defined(USE_RAYLIB_RENDERER)
  #include "backend/raylib_renderer.hpp"
#elif defined(USE_SDL_RENDERER)
  #include "backend/sdl_renderer.hpp"
#elif defined(USE_OPENGL_RENDERER)
  #include "backend/opengl_renderer.hpp"
#else
  #error "No renderer backend selected!"
#endif

namespace game {
  class RendererFactory {
  public:

    // create renderer
    // return unique_ptr to selected renderer backend
    static std::unique_ptr<Renderer> create() {
      #if defined(USE_RAYLIB_RENDERER)
        return std::make_unique<RaylibRenderer>();
	  
      #elif defined(USE_SDL_RENDERER)
        return std::make_unique<SDLRenderer>();

      #elif defined(USE_OPENGL_RENDERER)
        return std::make_unique<OpenGLRenderer>();

      #else
        return nullptr;
      #endif
    }

    // get backend name
    static constexpr const char* get_backend_name() {
      #if defined(USE_RAYLIB_RENDERER)
        return "raylib";
	  
      #elif defined(USE_SDL_RENDERER)
        return "sdl";

      #elif defined(USE_OPENGL_RENDERER)
        return "opengl";

      #else
        return "unknown";
      #endif
    }

    static constexpr bool is_backend_available(const char* name) {
      #if defined(USE_RAYLIB_RENDERER)
        return (std::string_view(name) == "raylib");
	  
      #elif defined(USE_SDL_RENDERER)
        return (std::string_view(name) == "sdl");

      #elif defined(USE_OPENGL_RENDERER)
        return (std::string_view(name) == "opengl");

      #else
        return false;
      #endif
    }
    
  };
}
