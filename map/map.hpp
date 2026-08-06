#pragma once

#include <iostream>
#include <string>
#include <fstream>
#include <expected>
#include <optional>
#include <vector>
#include <filesystem>

#define MAX_MAP_HEIGHT 100

namespace game {
  // Error types for better handling,
  enum class MapLoadError {
    FileNotFound,
    FileOpenFailed,
    EmptyFile,
    InvalidCharacter,
    InvalidWidths,
    TooManyRows,
    MemoryAllocFailed
  };

  // MapLoadError to error msg
  const char* to_string(MapLoadError error) noexcept;

  enum class Tile : uint8_t {
    Empty = 0,
    Wall = 1
  };

  // Modern Map class with RAII(Resource Acquisition Is Initialization):
  // Memory allocated in constructor and free on destructor automatically
  // No manual delete call and no memory leaks
  class Map {
  public:
    // #############################################
    //            DEFAULT CONSTRUCTOR
    // #############################################
    Map() = default;

    // #############################################
    //          MOVING OPERATION DISABLE
    // #############################################
    // Move constructor
    // USAGE: Map newMap = std::move(oldMap);
    Map(Map&& other) noexcept = default;

    // Move assignment
    // USAGE: newMap = std::move(oldMap);
    // SELF MOVE: map = std::move(map) // undefined behavior *compiler warns*
    Map& operator=(Map&& other) noexcept = default;

    // #############################################
    //                COPY DISABLE
    // #############################################
    // RAII principle: Explicit ownership, not implicit sharing
    // Map are unique data not shared resources
    //
    // If copy is needed (copying intentionally, not accidental):
    // Map copy = Map::load_from_file("same.txt").value();
    // Or implement clone() method
    Map(const Map&) = delete;	// Map m2 = m1 (disable)
    Map& operator=(const Map&) = delete; // m2 = m1 (disable)

    // #############################################
    //                FACTORY METHOD 
    // #############################################
    // Loading from file
    // path (cross-platform path handling)
    // returns valid Map or error code
    //
    // USAGE EXAMPLE:
    //   auto result = Map::load_from_file("map.txt");
    //   if (!result) {
    //     handle_error
    //   }
    //   Map myMap = std::move(result.value());
    static std::expected<Map, MapLoadError>
    load_from_file(const std::filesystem::path& path);

    // #############################################
    //                 ACCESS-ors
    // #############################################
    // for read-only properties
    // get_width();  // Compiler warning: return value ignored
    [[nodiscard]] int get_width() const noexcept { return width_; }
    [[nodiscard]] int get_height() const noexcept { return height_; }

    // #############################################
    //                 TILE ACCESS
    // #############################################
    // Bound-checked tile access (slow but safe)
    // This function does bounds check EVERY call.
    //   - For inner loops (pathfinding, rendering) use operator() instead.
    //   - For user input or external calls, use this safe version.
    //
    // std::optional returns Tile if valid or std::nullopt if out of bounds.
    //   
    // USAGE:
    //   auto tile = map.get_tile(100, 200);
    //   if (tile) {
    //       // Safe: we know it's valid
    //   }
    //
    // SEE ALSO: Tile operator()(int x, int y);
    [[nodiscard]] std::optional<Tile> get_tile(int x, int y) const noexcept;

    // Unchecked access (for performance)
    // USAGE: pathfinding, A*, BFS or other algo for fast
    // Passing invalid coord -> undefined behavior
    // SEE ALSO: optinal<Tile> get_tile(int x, int y);
    [[nodiscard]] Tile operator()(int x, int y) const noexcept;

    // #############################################
    //             GAME LOGIC HELPER
    // #############################################
    // Check if position is walkable
    // Empty = walkable, Wall = blocked
    // [TODO] Lava = walkable but hurts
    [[nodiscard]] bool is_walkable(int x, int y) const noexcept;
    
    // Check if position is wall
    [[nodiscard]] bool is_wall(int x, int y) const noexcept;

    // #############################################
    //               DEBUG UTILITY
    // #############################################
    // Debug printing
    // Prints ASCII art of map (0 for empty, 1 for wall)
    void debug_print() const;

    // #############################################
    //              MEMORY MANAGEMENT
    // #############################################
    // Clear all tiles (releases memory)
    // WHY NOT in destructor? Destructor already releases memory.
    // clear() is for reusing Map object (loading multiple levels).
    void clear() noexcept;

  private:
    // #############################################
    //              PRIVATE MEMORY
    // #############################################

    // Why tiles vector of vector instead of flat 1D
    //   - Each row owns its memory (RAII automatically)
    //   - Allow non-rectangular maps (we use rectangular for now)
    // 
    // tiles[x+y*width] is faster(cache friendly) but:
    //   - Need custom iterator
    //   - Harder to debug
    std::vector<std::vector<Tile>> tiles_;
    int width_ = 0, height_ = 0;
    
    // #############################################
    //             INTERNAL HELPERS
    // #############################################
    // Internal loading logic
    std::expected<void, MapLoadError>
    load_(const std::filesystem::path& path);

    // validate single line
    static bool validate_line_(std::string_view line, int line_number) noexcept;

    // build title grid from validate line
    std::expected<void, MapLoadError>
    build_tiles_(std::vector<std::string>&& raw_lines);
  };
}

// [MAYBE LATER]
  /**
   // configuration structure
   struct MapLoadConfig {
   int max_height        = 1000;
   int max_width         = 1000;
   bool skip_empty_lines = true;
   bool trim_whitespace  = true;
   };

   // convenience loader function (C-style interface)
   // Why default config parameter? Callers can ignore config for simple cases:
   //   auto map = MapLoader::load("map.txt");  // Uses defaults
   //   auto map = MapLoader::load("map.txt", custom);  // Advanced usage
   //
   // seperate class with static method for extensible and 
   // backward compatibility (old code calls MapLoader::load() not Map::load_from_file())
   //
   // seperate from load_from_file, bcz adding parameter breaks existing code
   class MapLoader {
   public:
   static std::expected<Map, MapLoadError>
   load(const std::filesystem::path& path, const MapLoadConfig& config = {});
   };
  */
