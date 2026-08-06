#include "player.hpp"

namespace game {
  const char* to_string(PlayerSpawnError error) noexcept {
    switch (error) {
    case PlayerSpawnError::NoSpawnFound:
      return "[ERROR] No valid spawn position in map";
    case PlayerSpawnError::MapNotLoaded:
      return "[ERROR] Map is not loaded or is empty";
    case PlayerSpawnError::InvalidMap:
      return "[ERROR] Map is invalid (null or corrupted)";
    case PlayerSpawnError::OutOfBounds:
      return "[ERROR] Spawn position out of map bounds";
    default:
      return "[ERROR] Unknown player error";
    }
  }

  // find spawn position, first possible
  std::optional<std::pair<double, double>>
  Player::find_spawn_position_(const Map& map) noexcept {
    const int width = map.get_width();
    const int height = map.get_height();

    if (width == 0 || height == 0) return std::nullopt;

    // first walkable tile
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
	if (map.is_walkable(x, y)) {
	  return std::make_pair(
				static_cast<double>(x) + 0.5,
				static_cast<double>(y) + 0.5
				);
	}
      }	// end for loop x 
    }	// end for loop y

    return std::nullopt;
  }

  // spawn
  std::expected<void, PlayerSpawnError> Player::spawn(const Map& map) {
    if (map.get_width() == 0 || map.get_height() == 0)
      return std::unexpected(PlayerSpawnError::MapNotLoaded);

    // return std::pair<double, double>
    auto spawn_pos = find_spawn_position_(map);
    if (!spawn_pos.has_value()) {	// if (!spawn_pos) {}
      return std::unexpected(PlayerSpawnError::NoSpawnFound);
    }

    x_ = spawn_pos->first;
    y_ = spawn_pos->second;

    // =========================
    dir_x_ = -1.0; dir_y_ = 0.0;
    plane_x_ = 0.0; plane_y_ = config_.fov;
    // =========================
  
    return {};
  }

  // w/o collision
  void Player::set_position(double new_x, double new_y) noexcept {
    x_ = new_x; y_ = new_y;
  }

  // set with normalization
  void Player::set_direction(double new_dir_x, double new_dir_y) noexcept {
    const double len = std::sqrt(new_dir_x * new_dir_x + new_dir_y * new_dir_y);
    if (len > 0) {
      dir_x_ = new_dir_x / len;
      dir_y_ = new_dir_y / len;
    }
  }

  void Player::set_plane(double new_plane_x, double new_plane_y) noexcept {
    plane_x_ = new_plane_x;
    plane_y_ = new_plane_y;
  }

  void Player::move_forward(double delta_time, const Map& map) {
    // unit per second to unit per frame
    const double speed = delta_time * config_.move_speed;
  
    const double new_x = x_ + dir_x_ * speed;
    const double new_y = y_ + dir_y_ * speed;

    if (try_move_(new_x, y_, map)) { x_ = new_x; }
    if (try_move_(x_, new_y, map)) { y_ = new_y; }
  }

  void Player::move_backward(double delta_time, const Map& map) {
    // half speed
    const double speed = delta_time * config_.move_speed * 0.5;
  
    const double new_x = x_ - dir_x_ * speed;
    const double new_y = y_ - dir_y_ * speed;

    if (try_move_(new_x, y_, map)) { x_ = new_x; }
    if (try_move_(x_, new_y, map)) { y_ = new_y; }
  }

  void Player::strafe_left(double delta_time, const Map& map) {
    const double speed = delta_time * config_.move_speed;
  
    // (-dir_y, dir_x)
    const double new_x = x_ - dir_y_ * speed;
    const double new_y = y_ + dir_x_ * speed;

    if (try_move_(new_x, y_, map)) { x_ = new_x; }
    if (try_move_(x_, new_y, map)) { y_ = new_y; }
  }

  void Player::strafe_right(double delta_time, const Map& map) {
    const double speed = delta_time * config_.move_speed;
  
    // (dir_y, -dir_x)
    const double new_x = x_ + dir_y_ * speed;
    const double new_y = y_ - dir_x_ * speed;

    if (try_move_(new_x, y_, map)) { x_ = new_x; }
    if (try_move_(x_, new_y, map)) { y_ = new_y; }
  }

  void Player::rotate(double angle) noexcept {
    // 2D rotation of direction and plane vector.
    // 
    //   [cos(θ)  -sin(θ)] * [dir_x]   and   [plane_x]
    //   [sin(θ)   cos(θ)] * [dir_y]   and   [plane_y]
    //   => (cos(θ)*dir_x - sin(θ)*dir_y)
    //   => (sin(θ)*dir_x + cos(θ)*dir_y)
    const double old_dir_x = dir_x_, old_plane_x = plane_x_;
    dir_x_ = dir_x_    * std::cos(angle) - dir_y_ * std::sin(angle);
    dir_y_ = old_dir_x * std::sin(angle) + dir_y_ * std::cos(angle);

    plane_x_ = plane_x_    * std::cos(angle) - plane_y_ * std::sin(angle);
    plane_y_ = old_plane_x * std::sin(angle) + plane_y_ * std::cos(angle);
  }

  // collision
  bool Player::is_colliding_
  (double pos_x, double pos_y, const Map& map) const noexcept {
    const double radius = config_.collision_radius;

    // check if any part of body(circle) overlap wall
    const std::vector<std::pair<double, double>> check_points = {
      // center point
      {pos_x, pos_y},

      // 4 neighbor
      {pos_x + radius, pos_y},	// right
      {pos_x - radius, pos_y},	// left
      {pos_x, pos_y + radius},	// up
      {pos_x, pos_y - radius},	// down

      // 4 diagonals neighbor (corner of circle)
      {pos_x + radius * 0.7, pos_y + radius * 0.7}, // top right
      {pos_x - radius * 0.7, pos_y + radius * 0.7}, // top left
      {pos_x + radius * 0.7, pos_y - radius * 0.7}, // down right
      {pos_x - radius * 0.7, pos_y - radius * 0.7}, // down left
    };

    // checking each point
    for (const auto& point : check_points) {
      double cx = point.first;
      double cy = point.second;

      // world to grid coord
      const int grid_x = static_cast<int>(std::floor(cx));
      const int grid_y = static_cast<int>(std::floor(cy));

      // map bound
      if (grid_x < 0 || grid_y < 0 ||
	  grid_x >= map.get_width() || grid_y >= map.get_height()) {
	return true;
      }

      // wall detection
      if (map.is_wall(grid_x, grid_y)) {
	return true;
      }
    }
  
    return false;
  }

  bool Player::is_colliding(const Map& map) const noexcept {
    return is_colliding_(x_, y_, map);
  }

  bool Player::is_position_valid_
  (double pos_x, double pos_y, const Map& map) const noexcept {
    const int grid_x = static_cast<int>(std::floor(pos_x));
    const int grid_y = static_cast<int>(std::floor(pos_y));

    if (grid_x < 0 || grid_y < 0 ||
	grid_x >= map.get_width() || grid_y >= map.get_height()) {
      return false;
    }
  
    return map.is_walkable(grid_x, grid_y);
  }

  bool Player::can_move_to
  (double new_x, double new_y, const Map& map) const noexcept {
    return !is_colliding_(new_x, new_y, map);
  }

  bool Player::try_move_(double new_x, double new_y, const Map& map) const noexcept {
    return can_move_to(new_x, new_y, map);
  }

  void Player::reset() noexcept {
    x_ = 0.0;
    y_ = 0.0;
    dir_x_ = -1.0;
    dir_y_ = 0.0;
    plane_x_ = 0.0;
    plane_y_ = config_.fov;
  }

  void Player::debug_print() const noexcept {
    std::cout << "=============================================\n";
    std::cout << "                PLAYER INFO                  \n";
    std::cout << "=============================================\n";
    std::cout << "Direction: (" << dir_x_ << ", " << dir_y_ << ")\n";
    std::cout << "Angle: " << get_angle() * 180.0 / M_PI << "degrees\n";
    std::cout << "Plane: (" << plane_x_ << ", " << plane_y_ << ")\n";
    std::cout << "FOV: " << config_.fov << "\n";
    std::cout << "Move speed: " << config_.move_speed << "\n";
    std::cout << "Rot speed: " << config_.rot_speed << "\n\n";
  }

  //   Player Factory
  std::expected<Player, PlayerSpawnError> PlayerFactory::create_spawned
  (const Map& map, const PlayerConfig& config) {
    Player player(config);
    auto result = player.spawn(map);
    if (!result) {
      return std::unexpected(result.error());
    }
    return player;
  }

  //   Player Controller
  bool PlayerController::try_move_(double dx, double dy, const Map& map) noexcept {
    const double new_x = player_.get_x() + dx;
    const double new_y = player_.get_y() + dy;

    if (player_.can_move_to(new_x, player_.get_y(), map)) {
      player_.set_position(new_x, player_.get_y());
    }
    if (player_.can_move_to(player_.get_x(), new_y, map)) {
      player_.set_position(player_.get_x(), new_y);
    }

    return true;
  }

  void PlayerController::try_rotate_(double angle) noexcept {
    player_.rotate(angle);
  }

  // keyboard movements
  void PlayerController::move_forward(double delta_time, const Map& map) {
    const double speed = delta_time * move_speed_;
    try_move_(player_.get_dir_x() * speed, player_.get_dir_y() * speed, map);
  }

  void PlayerController::move_backward(double delta_time, const Map& map) {
    const double speed = delta_time * move_speed_ * 0.5;
    try_move_(-player_.get_dir_x() * speed, -player_.get_dir_y() * speed, map);
  }

  void PlayerController::strafe_left(double delta_time, const Map& map) {
    const double speed = delta_time * move_speed_;
    try_move_(-player_.get_dir_y() * speed, player_.get_dir_x() * speed, map);
  }

  void PlayerController::strafe_right(double delta_time, const Map& map) {
    const double speed = delta_time * move_speed_;
    try_move_(player_.get_dir_y() * speed, -player_.get_dir_x() * speed, map);
  }

  // keyboard rotation
  void PlayerController::rotate_left(double delta_time) noexcept {
    const double speed = delta_time * rot_speed_;
    try_rotate_(-speed);
  }

  void PlayerController::rotate_right(double delta_time) noexcept {
    const double speed = delta_time * rot_speed_;
    try_rotate_(speed);
  }

  // key states
  void PlayerController::key_pressed(char key) noexcept {
    switch (key) {
    case 'w':
    case 'W':
      key_w_ = true; break;
    case 's':
    case 'S':
      key_s_ = true; break;
    case 'a':
    case 'A':
      key_a_ = true; break;
    case 'd':
    case 'D':
      key_d_ = true; break;
    case 0x25:
      key_left_ = true; break;   // Left Arrow
    case 0x27:
      key_right_ = true; break;  // Right Arrow
    default:
      break;
    }
  }

  void PlayerController::key_released(char key) noexcept {
    switch (key) {
    case 'w':
    case 'W':
      key_w_ = false; break;
    case 's':
    case 'S':
      key_s_ = false; break;
    case 'a':
    case 'A':
      key_a_ = false; break;
    case 'd':
    case 'D':
      key_d_ = false; break;
    case 0x25:
      key_left_ = false; break;   // Left Arrow
    case 0x27:
      key_right_ = false; break;  // Right Arrow
    default: break;
    }
  }

  void PlayerController::reset_key() noexcept {
    key_w_ = false;
    key_s_ = false;
    key_a_ = false;
    key_d_ = false;
    key_left_ = false;
    key_right_ = false;
  }

  // continuos input handler
  void PlayerController::update(double delta_time, const Map& map) noexcept {
    const double move_step = move_speed_ * delta_time;
    const double rot_step = rot_speed_ * delta_time;

    // movement
    if (key_w_)
      try_move_(player_.get_dir_x() * move_step, player_.get_dir_y() * move_step, map);
    if (key_s_)
      try_move_(-player_.get_dir_x() * move_step, -player_.get_dir_y() * move_step, map);
    if (key_a_)
      try_move_(-player_.get_dir_y() * move_step, player_.get_dir_x() * move_step, map);
    if (key_d_)
      try_move_(player_.get_dir_y() * move_step, -player_.get_dir_x() * move_step, map);
    
    if (key_left_)
      try_rotate_(-rot_step);
    if (key_right_)
      try_rotate_(rot_step);
  }
}
