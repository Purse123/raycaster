// ============================================================
//                      player.hpp
// ============================================================
// - This module is ment to handle player like in W3D style
//   raycasting engine. *camera plane approach*
// - Player has position (x, y), direction vector (dir_x,dir_y)
//   and camera plane vector (plane_x, plane_y) perpendicular
//   to direction.
// - It make raycasting efficient.
// - RAII pattern is used.
// - disabled copying, move semantic allow transfer of ownership
// ============================================================
#pragma once

#include "../map/map.hpp"
#include <expected>
#include <optional>
#include <cmath>

namespace game {
  // ####################################################
  //                  ERROR HANDLING
  // ####################################################
  // this error is used with std::expected,
  // caller must check result before using player object
  enum class PlayerSpawnError {
    // No suitable spawn position found in map.
    // Map has no '0' (empty) 3x3 clear area.
    NoSpawnFound,

    // Map reference is not valid. (map is not loaded)
    // call spawn function after map is successfly loaded.
    // see: Map::load_from_file() result before spawning
    MapNotLoaded,

    // Map object is invalid state. (zero dimension or corrupted)
    // This can happen if Map was moved or default constructed without loading data.
    // see: Map::is_empty() check result.
    InvalidMap,

    // Spawn position calc places player outside map boundaries
    // It is safety catch for edge cases, should never happen if
    // find_spawn_position() work correctly
    OutOfBounds,
  };
  
  // PlayerSpawnError to string
  // USAGE: if (!result) {
  //            cerr << to_string(result.error()) << std::endl;
  //        }
  const char* to_string(PlayerSpawnError error) noexcept;

  // ####################################################
  //              PLAYER CONFIGURATION
  // ####################################################
  struct PlayerConfig {
    double move_speed = 3.0;	// unit per second
    double rot_speed = 2.5;	// radians per second
    double fov = 0.66;
    // 0.2 = 20% of tile. Player hitbox is circle with this radius
    // large enough to prevent wall clipping, small enough to fit through gaps
    double collision_radius = 0.2;
  };

  // ####################################################
  //                  PLAYER CLASS
  // ####################################################
  class Player {
  public:
    // #############################################
    //            DEFAULT CONSTRUCTOR
    // #############################################
    // create uninitialized player.
    // Player can be created before map is loaded.
    // Player is not usable until spawn() is successful.
    // COMMON USAGE:
    // Player player; player.spawn(map);
    Player() = default;
    
    // created explicitly, to prevent implicit conversion
    explicit Player(const PlayerConfig& config) : config_(config) {
        plane_y_ = config.fov;
    }

    // #############################################
    //              MOVING OPERATION
    // #############################################
    // Move constructor
    // USAGE: Player newPlayer = std::move(oldPlayer);
    Player(Player&& other) noexcept = default;
    
    // Move assignment
    // USAGE: newPlayer = std::move(oldPlayer);
    // SELF MOVE: player = std::move(player) // undefined behavior *compiler warns*
    Player& operator=(Player&& other) noexcept = default;

    // #############################################
    //                COPY DISABLE
    // #############################################
    // RAII principle: Explicit ownership, not implicit sharing
    // `delete` bcz Player are unique data not shared resources
    //
    // If copy is needed copying intentionally, not accidental:
    // - Accidental copes create duplicate player *i.e. bug*
    // - Player has no copyable resource, no deep copy needed
    // - if copy needed, explicitly create new player:
    //   USAGE: Player backup; backup.spawn(map); // seperate instance

    // Copy constructor
    Player(const Player&) = delete; // Player p2 = p1 (disable)
    // Copy assignment
    Player& operator=(const Player&) = delete; // p2 = p1 (disable)
    
    // #############################################
    //                SPAWNING
    // #############################################
    // Spawn player in the given map
    //
    // BRIEF:
    // - validate map is loaded and non empty.
    // - find suitable spawn position.
    // - set player position to spawn point.
    // - initialize direction and camera plane.
    //
    // USAGE:
    //   auto result = player.spawn(map);
    //   if (!result) {
    //       handle_error(result.error());
    //       return;
    //   } // player now ready to use
    //
    // NOTE: after spawn fail, player remains uninitialized,
    //       so check result before player utilities.
    std::expected<void, PlayerSpawnError> spawn(const Map& map);

    // #############################################
    //                 ACCESS-ors
    // #############################################
    // for read-only properties
    
    // Get player X position in world coord
    // Returns 0.0 if player not spawned.
    [[nodiscard]] double get_x() const noexcept { return x_; }

    // Get player Y position in world coord
    // Y is vertical axis on 2D map(row index), Z is vertical (height).
    //
    // Returns 0.0 if player not spawned.
    [[nodiscard]] double get_y() const noexcept { return y_; }

    // Get direction vector X component.
    //
    // Direction vector:
    // - unit vector pointing where player is looking.
    // - Length should be 1.0 (normalized)
    // - Used with camera plane for raycasting
    //
    // default value: -1 faces left
    // (1,0) would faces right, (0,-1) would faces up
    [[nodiscard]] double get_dir_x() const noexcept { return dir_x_; }
    
    // Get direction vector Y component.
    // should be normalized.
    // set_direction() handles normalization.
    [[nodiscard]] double get_dir_y() const noexcept { return dir_y_; }

    // Get camera plane X component.
    //
    // CAMERA PLANE:
    // - Vector perpendicular to direction that defines FOV.
    // - Length of plane / Length of direction = tan(FOV/2)
    // 
    // seperate plane allows changing FOV independent of direction.
    // Zoom in/out w/o changing where player looks
    [[nodiscard]] double get_plane_x() const noexcept { return plane_x_; }

    // Get camera plane Y component.
    // SEE: get_plane_x()
    [[nodiscard]] double get_plane_y() const noexcept { return plane_y_; }

    // Get angle
    [[nodiscard]] double get_angle() const noexcept {
      return std::atan2(dir_y_, dir_x_);
    }

    // Get player current configuration
    // read only view of config
    // USAGE: to access movement speed, FOV, etc for calculation
    [[nodiscard]] const PlayerConfig& get_config() const noexcept { return config_; }

    // get player grid x position, floor division of x positions
    [[nodiscard]] int get_grid_x() const noexcept {
      return static_cast<int>(std::floor(x_));
    }
    
    // get player grid y position(tile row), floor division of x positions
    [[nodiscard]] int get_grid_y() const noexcept { 
        return static_cast<int>(std::floor(y_)); 
    }

    // #############################################
    //                 SET-ters
    // #############################################
    // write properties with validation

    // set player position with bound checking, to ensure within map bounds
    // no collision check with walls
    // USAGE: player.set_position(5.5, 3.5);  // Center of tile (5,3)
    void set_position(double new_x, double new_y) noexcept;

    // set direction vector with normalization, must be unit length
    // for correct raycasting and rotation calculations.
    //
    // passing zero vector (0, 0) will cause division by zero,
    // function handles it by setting to default (-1, 0)
    //
    // Direction changes should update camera plane to maintain perpendicualrity.
    // use sqrt() for normalization, called when direction change not per frame
    void set_direction(double new_dir_x, double new_dir_y) noexcept;

    // Set camera plane directly
    // Normal plane is derived from direction, may break raycasting if manual change
    // plane should remain perpendicular to direction.
    void set_plane(double new_plane_x, double new_plane_y) noexcept;

    // #############################################
    //                 MOVEMENT
    // #############################################
    // move player forward in facing direction
    // moves along direction vector (dir_x, dir_y)
    // 
    // Frame-rate independent: Distance = speed * delta_time
    // DELTA TIME: consistent movement speed regardless of FPS
    //             - At 60 FPS: moves speed/60 frames
    //             - At 30 FPS: moves speed/30 frames
    // 
    // Split Axis: try X movement first then y, allows "wall sliding"
    // Player slides along wall instead of getting stuck on corners
    // 2 collision checks per movement, called every frame during movement.
    void move_forward(double delta_time, const Map& map);
    
    // move player backward
    // see: move_forward()
    void move_backward(double delta_time, const Map& map);
    
    // strafe: move perpendicular to facing direction
    // 
    // strage direction: (-dir_y, dir_x) -> perpendicular to direction
    // if facing up (0,1), strafe left = (-1,0)
    // if facing right (1,0), strafe left = (0,1)
    void strafe_left(double delta_time, const Map& map);
    void strafe_right(double delta_time, const Map& map);

    // Rotate player by angle(radian)
    //
    // Rotation matrix: 2D rotation of direction and plane vector.
    //   [cos(θ)  -sin(θ)] * [dir_x]   and   [plane_x]
    //   [sin(θ)   cos(θ)] * [dir_y]   and   [plane_y]
    //
    // NOTE:
    //   - Direction and plane must rotate together
    //     to maintain perpendicularity and FOV.
    //   - clockwise rotation = -ve angle, left turn
    //   - sin() and cos() *relatively expensive*, every frame during rotation *good*
    void rotate(double angle) noexcept;

    // #############################################
    //                 CONFIGURATION
    // #############################################
    // Update player configuration at runtime
    // update camera plane y from FOV value
    //
    // USAGE:
    //   PlayerConfig newConfig;
    //   newConfig.move_speed = 0.1;
    //   player.set_config(newConfig);
    void set_config(const PlayerConfig& new_config) noexcept {
      config_ = new_config;

      // preserve plane orientation
      // only rescale length to FOV value
      const double len = std::sqrt(plane_x_ * plane_x_ + plane_y_ * plane_y_);
      if (len > 1e-9) {
	const double scale = config_.fov / len;
	plane_x_ *= scale;
	plane_y_ *= scale;
      } else {
	plane_x_ = dir_y_ * config_.fov;
	plane_y_ = -dir_x_ * config_.fov;
      }
    }

    // #############################################
    //            COLLISION DETECTION
    // #############################################
    // check if player is currently colliding
    // Used to check if player is inside a wall before rendering.
    // Safety function for edge cases, normal movement should prevent collision
    [[nodiscard]] bool is_colliding(const Map& map) const noexcept;

    // check if player can move to given position without colliding
    // 
    // BRIEF:
    // - Validates position is within map bound.
    // - Check if all corner point of player hitbox are walkable
    //
    // Player hitbox: see collision_radius in struct PlayerConfig;
    // check 4 point: top, bottom, left, right and center of circle
    // called twice per movement (X and Y axes), every frame during movement.
    [[nodiscard]] bool can_move_to(double new_x, double new_y, const Map& map) const noexcept;

    // #############################################
    //                 UTILITY
    // #############################################
    // Reset player to default uninitialized state
    // see: struct PlayerConfig;
    //
    // USAGE: before spawning new player
    //        player.reset();
    //        player.spawn(newMap);
    //
    // NOTE: after reset, player is uninitialized
    //       so must call spawn() before using movement/access functions.
    void reset() noexcept;

    // Print player state for debugging
    // FORMAT: *may_change
    //   Player:     (2.5, 3.5)
    //   Grid:       (2  , 3)
    //   Direction:  (-0.5, -0.5)
    //   Plane:  (-0.15, -0.15)
    //   Config: Speed=0.05, FOV=0.66, Radius=0.2
    //
    // USAGE: #ifdef DEBUG
    //          player.debug_print();
    //        #endif     // not for release
    void debug_print() const noexcept;

  private:
    // #############################################
    //               PRIVATE MEMBERS
    // #############################################
    // player position in world coord
    double x_ = 0.0, y_ = 0.0;

    // Normalized Direction vector(unit vector pointing where player looks)
    // default: facing left (-1, 0)
    double dir_x_ = -1.0, dir_y_ = 0.0;

    // Camera plane vector (perpendicular to direction vector)
    // - define FOV: plane_length / dir_length = tan(FOV/2)
    // - for FOV = 66 deg: plane_length = 0.66 * dir_length
    // - plane_length: (-dir_y * 0.66, dir_x * 0.66)
    // DEFAULT: (0, 0.66) -> 66 deg FOV facing left
    double plane_x_ = 0.0, plane_y_ = 0.66;

    // Player configuration
    PlayerConfig config_;

    // #############################################
    //               PRIVATE HELPERS
    // #############################################
    // Find spawn position in map
    //
    // - Scan map tiles from top-left to bottom-right
    // - Find first '0' (empty) tile
    // - Check if 3x3 area around it is clear
    // - Return center of tile (x + 0.5, y + 0.5)
    //
    // 3x3 clear area to ensure player is not stuck/clipped
    //
    // RETURN: std::optional for spawn position maynot exist
    //         - Map with no empty tiles     -> std::nullopt
    //         - Map with no 3x3 clear area  -> std::nullopt
    static std::optional<std::pair<double, double>>
    find_spawn_position_(const Map& map) noexcept;

    // try to move player to new position w/ collision check
    // - Check if new position valid
    // - if valid update position & return true movement sucess
    bool try_move_(double new_x, double new_y, const Map& map) const noexcept;

    // Check if a position is colliding w/ walls
    // check if player circle at (pos_x, pos_y) overlaps w/ wall tiles.
    bool is_colliding_(double pos_x, double pos_y, const Map& map) const noexcept;

    // Validate position *within bound & not in wall*
    // wrt player hitbox corner not inside walls
    bool is_position_valid_(double pos_x, double pos_y, const Map& map) const noexcept;
  };

  // #############################################
  //               PLAYER FACTORY
  // #############################################
  // It is used for convenient creation and initialization of Player.
  // This pattern seperates creation logic from usage
  // - Single step creation + spawning
  // - Error handling via std::expected
  //
  // Factory bcz it has two-phase initialization (construction + spawn)
  // Factory makes it single operation:
  //
  // USAGE:
  //   auto res = PlayerFactory::create_spawned(map, config);
  //   if (res) {
  //     Player player = std::move(res.value());
  //     // Use player
  //   }
  class PlayerFactory {
  public:
    // create a player and spawn it in given map and error handling
    // Config parameter, allow custom settings at creation time, default if not
    //
    // move operation should be use for no copy of player, no accident duplicates
    //
    // USAGE:
    //   auto player = PlayerFactory::create_spawned(map).value();
    // OR *with config*
    //   PlayerConfig config;
    //   config.move_speed = 0.3;
    //   auto player = PlayerFactory::create_spawned(map, config).value();
    //
    // NOTE: with RAII no need to clean up manually if spawn fails, obj is destroyed
    static std::expected<Player, PlayerSpawnError>
    create_spawned(const Map& map, const PlayerConfig& config = {});

    // Create a uninitialized player
    // convenience wrapper around Player{} makes intention clear (default/empty state)
    static Player create_default() { return Player{}; }
  };

  // #############################################
  //           KEYBOARD ONLY CONTROLLER
  // #############################################
  // Handle single key press and continuous keys
  // All movement uses delta_time for frame-rate independent speed.
  // 
  // KEY MAPPING:
  // - WASD: Movement (forward, backward, strafe left/right)
  // - Arrow Keys: Rotation (left/right)
  // - Holding keys = continuous movement
  class PlayerController {
  public:
    // #############################################
    //                CONSTRUCTOR
    // #############################################
    // Constructor to bind controller to a player
    // It must be created explicitly
    // to prevent implicit conversion from Player to controller
    //   PlayerController controller(player);
    explicit PlayerController(Player& player): player_(player) {}

    // #############################################
    //               KEYBOARD INPUT
    // #############################################
    // arrow key for rotation
    void rotate_left(double delta_time) noexcept;
    void rotate_right(double delta_time) noexcept;

    // Applies movement along direction vector
    // Distance = move_speed * dt
    // check collision before moving, split axis for sliding
    void move_forward(double delta_time, const Map& map);
    void move_backward(double delta_time, const Map& map); // half speed, speed *= 0.5
    
    // move perpendicular to facing direction
    // strafing direction = (-dir_y, dir_x)
    void strafe_left(double delta_time, const Map& map);
    void strafe_right(double delta_time, const Map& map);

    // #############################################
    //   Continuous Input (frame by frame update)
    // #############################################
    // check which key is hold, apply move/rotate. dt for frame-rate independent
    // called every frame during game loop.
    // USAGE: controller.update(delta_time, map);
    void update(double delta_time, const Map& map) noexcept;

    // #############################################
    //     key states - press/release event
    // #############################################
    // register key pressed for continuous
    // SUPPORTED KEY: 'w','a','s','d','W','A','S','D', arrow key(left, right)
    // USAGE: in input polling loop
    //        if (key_down('w'))
    //          controller.key_pressed('w');
    void key_pressed(char key) noexcept;

    // register key release for continuous
    // USAGE: in input polling loop
    //        if (key_up('w'))
    //          controller.key_released('w');
    void key_released(char key) noexcept;

    // clear Key status
    void reset_key() noexcept;

    // #############################################
    //               CONFIGURATION
    // #############################################
    // movement speed override, allow runtime speed changes(powerup, effects)
    // USAGE: controller.set_move_speed(0.1);
    void set_move_speed(double speed) noexcept { move_speed_ = speed; }
    
    // rotation speed override
    // USAGE: controller.set_rot_speed(0.06);
    void set_rot_speed(double speed) noexcept { rot_speed_ = speed; }

    // set player configuration
    // update controller config and player config.
    //
    // USAGE: PlayerConfig newConfig;
    //        newConfig.move_speed = 0.1;
    //        controller.set_config(newConfig);
    void set_config(const PlayerConfig& config) noexcept {
      this->config_ = config;
      move_speed_ = config.move_speed;
      rot_speed_ = config.rot_speed;
      player_.set_config(config);
    }
    
  private:
    // #############################################
    //               PRIVATE MEMBERS
    // #############################################
    // Reference to player being controlled
    Player& player_;
    // local copy of player configuration
    PlayerConfig config_;

    double move_speed_ = 3.0;
    double rot_speed_ = 2.5;
    double collision_radius_ = 0.2;

    // Key state flags for continuous input
    // In sync with actual keyboard state
    // key_pressed() sets true, key_released() sets false.
    bool key_w_ = false;	// Forward
    bool key_s_ = false;	// Backward
    bool key_a_ = false;	// Strafe left
    bool key_d_ = false;	// Strafe right
    bool key_left_ = false;	// Rotate left
    bool key_right_ = false;	// Rotate right

    // #############################################
    //               HELPER FUNCTION
    // #############################################
    bool try_move_(double dx, double dy, const Map& map) noexcept; // w/ collision
    void try_rotate_(double angle) noexcept;
  };
}
