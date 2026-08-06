#include "renderer.hpp"
#include "raycaster.hpp"

namespace game {
  RaycastResult cast_ray(const Map& map, const Player& player, int screen_x,
				int screen_width, int screen_height) noexcept {
    // calculate ray direction
    // camera_x = -1.0(left edge) to 1.0(right edge)
    // 
    // working:
    // screen_width = 640
    // screen_x = 0 to 639
    // screen_x / screen_width = 0 to 1
    // 2* (screen_x / screen_width) = 0 to 2
    // 2* (screen_x / screen_width) - 1 = -1 to 1
    const double camera_x = 2.0 * screen_x / static_cast<double>(screen_width) - 1.0;

    // calculate ray direction vector (important formula in w3d)
    // starting position is player x,y & dir is below simlar to prev concept
    // FORMULA:
    //   ray_direction = player_direction + camera_plane * camera_x
    // looking right = (1, 0), looking left = (-1, 0)
    // looking up = (0, -1), looking down = (0, 1)
    // left and up = (-0.7, -0.7)  (diagonal)
    const double ray_dir_x = player.get_dir_x() + player.get_plane_x() * camera_x;
    const double ray_dir_y = player.get_dir_y() + player.get_plane_y() * camera_x;

    // initialize map position
    // convert player world position to tile position
    int map_x = static_cast<int>(player.get_x());
    int map_y = static_cast<int>(player.get_y());

    // determine direction choose to step through grid
    // if ray_dir_x < 0: ray goes left, so step_x = -1
    // if ray_dir_x > 0: ray right left, so step_x = 1
    const int step_x = (ray_dir_x < 0) ? -1 : 1;
    const int step_y = (ray_dir_y < 0) ? -1 : 1;

    // Delta Distance to find how far does the ray travel
    // without hitting wall without checking every pixel
    //
    // This is the direction ray must travel to move exactly 1 tile in X or Y direction
    // smaller ray_dir_x = larger delta_dist_x
    const double delta_dist_x = (ray_dir_x != 0)? std::abs(1.0 / ray_dir_x) : 1e10;
    const double delta_dist_y = (ray_dir_y != 0)? std::abs(1.0 / ray_dir_y) : 1e10;

    // initial distance to next tile boundary on X and Y axis
    double side_dist_x = (ray_dir_x < 0)? (player.get_x() - map_x) * delta_dist_x:
      (map_x + 1.0 - player.get_x()) * delta_dist_x;
    double side_dist_y = (ray_dir_y < 0)? (player.get_y() - map_y) * delta_dist_y:
      (map_y + 1.0 - player.get_y()) * delta_dist_y;

    // DDA algorithm (digital differential analyzer)
    // walk through grid one tile at a time, it continue until hitting wall
    int side = 0;	   // 0 = vertical (X side), 1 = horizontal (Y side) hit
    bool hit = false;

    // core DDA loop until hitting wall
    while (!hit) {
      if (side_dist_x < side_dist_y) {
	side_dist_x += delta_dist_x;
	map_x += step_x;
	side = 0;
      }
      else {
	side_dist_y += delta_dist_y;
	map_y += step_y;
	side = 1;
      }

      // hit wall
      if (map.is_wall(map_x, map_y)) {
	hit = true;
	break;
      }
    }

    // calculate perpendicular distance to wall
    // PREVENTS fisheye distortion
    //
    // FORMULA: 
    // If hit vertical wall (side == 0): perp_dist = side_dist_x - delta_dist_x
    // If hit horizontal wall (side == 1): perp_dist = side_dist_y - delta_dist_y
    // SUBTRACT DELTA: We want distance to the wall,
    // not the distance after we stepped past it.
    double perp_dist;
    if (side == 0) {
      perp_dist = (side_dist_x - delta_dist_x);
    }
    else {
      perp_dist = (side_dist_y - delta_dist_y);
    }

    // calculate wall height, the closer the wall -> the taller it appear
    // const int line_height = static_cast<int>(screen_width / perp_dist);
    const int line_height =
      (perp_dist > 1e-6)
      ? static_cast<int>(screen_width / perp_dist)
      : screen_height;
    
    // calculate screen position
    // center the wall vertically on the screen
    // 
    // draw_start = top of wall, draw_end = bottom of wall
    // FUN FACT: w3d uses screen_width because of SQUARE buffer internally
    const int draw_start = -line_height / 2 + screen_height / 2;
    const int draw_end = line_height / 2 + screen_height / 2;

    // exact position on wall texture (0.0 to 1.0)
    // This tells us which column of the wall texture to draw.
    // wall_x = 0.0 = left side of texture
    // wall_x = 0.5 = middle of texture
    // wall_x = 1.0 = right side of texture
    //
    // EXAMPLE: Hit vertical wall at x = 5.0
    // player_y = 2.5, perp_dist = 2.0, ray_dir_y = 0.3
    // wall_x = 2.5+2.0*0.3 = 3.1
    // wall_x -= floor(3.1) = 0.1
    // => texture at column 10% from left
    double wall_x;
    if (side == 0) {
      wall_x = player.get_y() + perp_dist * ray_dir_y;
    } else {
      wall_x = player.get_x() + perp_dist * ray_dir_x;
    }
    wall_x -= std::floor(wall_x); // keep fractional

    return {
      perp_dist,		// distance to wall
      side,			// vertical(0) or horizontal(1) wall
      map_x, map_y,		// grid x, y of hit tile
      wall_x,			// texture x coord (0.0 to 1.0)
      line_height,		// height in pixels
      draw_start, draw_end	// top & bottom px of wall
    };
  }

  RendererConfig::Color calculate_wall_color
  (const RendererConfig& config, const RaycastResult& ray, double max_depth) {
    
    // ray.perp_dist: distance from player to wall
    // max_depth: maximum rendering distance
    // normalized_distance = ray.perp_dist / max_depth
    // inverted distance(near = high, far = low)  = 1.0 - normalized_distance 
    // minimum value 0.1
    double depth_factor = 1.0 - (ray.perp_dist / max_depth);
    if (depth_factor < 0.1) { depth_factor = 0.1; }

    RendererConfig::Color color;
    
    // color interpolation: linear interpolation (LERP) between 2 color
    // FORMULA: color = far_color + (near_color - far_color) * depth_factor
    // far_color = dark wall color, near_color = light wall color
    color.r = static_cast<unsigned char>(config.wall_color_far.r +
       (config.wall_color_near.r - config.wall_color_far.r) * depth_factor);

    color.g = static_cast<unsigned char>(config.wall_color_far.g +
       (config.wall_color_near.g - config.wall_color_far.g) * depth_factor);

    color.b = static_cast<unsigned char>(config.wall_color_far.b +
       (config.wall_color_near.b - config.wall_color_far.b) * depth_factor);

    color.a = 255;

    // side wall shading
    // ray.side == 0 = front facing wall
    // ray.side == 1 = side facing wall -> darker
    if (ray.side == 1) {
      color.r = static_cast<unsigned char>(color.r * 0.8);
      color.g = static_cast<unsigned char>(color.g * 0.8);
      color.b = static_cast<unsigned char>(color.b * 0.8);
    }

    return color;
  }
}
