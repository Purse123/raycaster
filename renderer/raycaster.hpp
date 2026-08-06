#include "../player/player.hpp"
#include "../map/map.hpp"
#include "renderer.hpp"
#include <cmath>

namespace game {
  // It is core used in w3d like raycaster, containing all info needed
  // to draw single vertical strip of 3D view.
  // 
  // WORKING:
  // one ray is casted from player for each column of pixels on screen
  // each ray returns info about what wall it hit.
  // RaycastResult stores that info for one ray/column.
  struct RaycastResult {
    // perpendicular distance from player to wall surface.
    double perp_dist;

    // ray hit vertical (0 -> darker shade) or horizontal (1 -> lighter shading)
    // wall surface (at min dist)
    int side;

    // exact tile grid coord of wall that was hit
    int map_x, map_y;

    // exact position on wall texture where ray hit
    // to determine which column of wall texture to draw
    double wall_x;

    // height of wall on screen, determine by distance
    int line_height;

    // vertical range on screen, where column should be drawn
    int draw_start, draw_end;
  };

  // cast a single ray and return wall intersection data
  //
  // ALGORIGTH:
  // 1. Choose pixel column
  // 2. calc camera_x [-1 to 1]
  // 3. calc ray direction for that column (ray_dir_x, ray_dir_y)
  // 4. cast ray from player to that direction (choose short distance among 
  //    horizontal or vertical dist grid)
  // 5. find where it hit wall (w/ DDA)
  // 6. use info to draw pixel column
  RaycastResult cast_ray(const Map& map, const Player& player, int screen_x,
				int screen_width, int screen_height) noexcept;

  // ####################################################
  //                 COlOR CALCULATOR
  // ####################################################
  // EXAMPLE:
  // wall_color_near = {220, 220, 220}
  // wall_color_far  = {80, 80, 120}
  // max_depth = 20.0
  // perp_distance = 2.0
  // 
  // depth_factor = 1.0 - (perp_distance/max_depth)
  //              = 1.0 - (2.0/20.0)
  //              = 0.9
  // color:
  //   r = wall_color_far.r + (wall_color_near.r - wall_color_far.r) * depth_factor
  //     = 80 + (220-80) * 0.9
  //     = 206
  //   g = wall_color_far.g + (wall_color_near.g - wall_color_far.g) * depth_factor
  //     = 80 + (220-80) * 0.9
  //     = 206
  //   b = wall_color_far.b + (wall_color_near.b - wall_color_far.b) * depth_factor
  //     = 120 + (220-120) * 0.9
  //     = 210
  // side == 0     => no darkening
  //   color = {206, 206, 210}
  // side == 1     => darkening
  //   color = {92, 92, 116}
  RendererConfig::Color calculate_wall_color
  (const RendererConfig& config, const RaycastResult& ray, double max_depth);
}
