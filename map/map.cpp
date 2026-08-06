#include "map.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <expected>
#include <cassert>

namespace game {
  // MapLoadError to error msg
  const char* to_string(MapLoadError error) noexcept {
    switch(error) {
    case MapLoadError::FileNotFound:
      return "[ERROR] Map file not found at path";
    case MapLoadError::FileOpenFailed:
      return "[ERROR] Cannot open map file (check permissions)";
    case MapLoadError::EmptyFile:
      return "[ERROR] Map file is empty";
    case MapLoadError::InvalidCharacter:
      return "[ERROR] Invalid character in map (only '0' and '1' allowed)";
    case MapLoadError::InvalidWidths:
      return "[ERROR] Inconsistent row width in map";
    case MapLoadError::TooManyRows:
      return "[ERROR] Map exceeds maximum row limit";
    case MapLoadError::MemoryAllocFailed:
      return "[ERROR] Out of memory when loading map";
    default:
      return "[ERROR] Unknown map error";
    }
  }

    // Factory method
    // Loading from files
  std::expected<Map, MapLoadError>
  Map::load_from_file(const std::filesystem::path& path) {
    Map map;
    auto result = map.load_(path);
    if (!result) {
      return std::unexpected(result.error());
    }
    return map;
  }

  std::optional<Tile> Map::get_tile(int x, int y) const noexcept {
    if (x >= 0 && x < width_ && y >= 0 && y < height_) {
      return tiles_[y][x];
    }
    return std::nullopt;
  }

  Tile Map::operator()(int x, int y) const noexcept {
    assert(x >= 0 && x < width_ && y >= 0 && y < height_);
    return tiles_[y][x];
  }

  bool Map::is_walkable(int x, int y) const noexcept {
    auto tile = get_tile(x, y);
    return tile.has_value() && tile.value() == Tile::Empty;
  }

  bool Map::is_wall(int x, int y) const noexcept {
    auto tile = get_tile(x, y);
    return tile.has_value() && tile.value() == Tile::Wall;
  }

  void Map::debug_print() const {
    for (const auto& row : tiles_) {
      for (const auto& tile : row) {
	std::cout << (tile == Tile::Wall ? '1' : '0');
      }
      std::cout << '\n';
    }
  }

  void Map::clear() noexcept {
    tiles_.clear();
    width_ = 0;
    height_ = 0;
  }

  // core loading function
  std::expected<void, MapLoadError>
  Map::load_(const std::filesystem::path& path) {
    // open file with RAII
    std::ifstream fp(path);
    if (!fp.is_open()) {
      if (!std::filesystem::exists(path)) {
	return std::unexpected(MapLoadError::FileNotFound);
      }
      return std::unexpected(MapLoadError::FileOpenFailed);
    }

    // read from file
    std::vector<std::string> raw_lines;
    std::string line;

    int line_number = 0;
    int expected_width = -1;

    while (std::getline(fp, line)) {
      ++line_number;

      // remove \r
      if (!line.empty() && line.back() == '\r') {
	line.pop_back();
      }

      // skip empty lines
      if (line.empty()) {
	continue;
      }

      // validate char
      if (!validate_line_(line, line_number)) {
	return std::unexpected(MapLoadError::InvalidCharacter);
      }

      // validate width
      const int current_width = static_cast<int>(line.size());
      if (expected_width == -1) {
	expected_width = current_width;
      } else if (current_width != expected_width) {
	std::cerr << "Expected width " << expected_width
		  << " current widht " << current_width
		  << " at line " << line_number << "\n";
      
	return std::unexpected(MapLoadError::InvalidWidths);
      }

      // validate max height
      constexpr int MAX_MAP_H = MAX_MAP_HEIGHT;
      if (raw_lines.size() >= MAX_MAP_H) {
	std::cerr << "Map exceeds maximum height of " << MAX_MAP_H << std::endl;
	return std::unexpected(MapLoadError::TooManyRows);
      }
    
      raw_lines.push_back(std::move(line));
    }

    // validate empty file
    if (raw_lines.empty()) {
      return std::unexpected(MapLoadError::EmptyFile);
    }

    // build tile map
    return build_tiles_(std::move(raw_lines));
  }

  // validate each line 0 and 1 for now [TODO]
  bool Map::validate_line_(std::string_view line, int line_number) noexcept {
    for (size_t i = 0; i < line.size(); ++i) {
      const char c = line[i];
    
      if (c != '0' && c != '1') {
	std::cerr << "Invalid map char " << c
		  << " at row " << line_number
		  << " and column " << (i + 1) << std::endl;
	return false;
      }
    }
    return true;
  }

  // build tile grid run by load after validate each line
  // see: load(const std::filesystem::path& path);
  // see: validate_line(std::string_view line, int line_number) noexcept;
  std::expected<void, MapLoadError>
  Map::build_tiles_(std::vector<std::string>&& raw_lines) {
    height_ = static_cast<int>(raw_lines.size());
    width_ = static_cast<int>(raw_lines[0].size());

    // reserve memory
    tiles_.reserve(height_);

    // char '0', '1' to Tile enum
    for (auto& line: raw_lines) {
      std::vector<Tile> row;
      row.reserve(width_);

      for (char c: line) {
	row.push_back(c == '1' ? Tile::Wall : Tile::Empty);
      }

      tiles_.push_back(std::move(row));
    }

    return {};		       // return; or return void(); also works
  }
}


// std::expected<Map, MapLoadError>
// MapLoader::load(const std::filesystem::path& path, const MapLoadConfig& config) {
//   // [TODO] config for additional options
//   return Map::load_from_file(path);
// }
