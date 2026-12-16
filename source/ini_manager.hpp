#pragma once

#include <set>
#include <string>
#include <vector>

namespace o2nth {

constexpr const char* kDefaultGamesRoot = "sdmc:/switch/ounce2nx/games";
constexpr const char* kDefaultConfigDir = "sdmc:/config/Ounce2NX-Thai";
constexpr const char* kDefaultConfigPath = "sdmc:/config/Ounce2NX-Thai/config.ini";

struct GameEntry {
    std::string folder_name;
    std::string display_name;
    std::string ini_path;
    std::string language;

    bool is_thai() const {
        return language == "th";
    }
};

struct OverlayConfig {
    bool auto_apply_on_open = true;
    std::set<std::string> disabled_folders;
};

// Recursively create directory path (POSIX / libnx safe, no exceptions).
bool ensure_dir(const std::string& path);

// Load/save persistent overlay settings (auto_apply_on_open & disabled games).
OverlayConfig load_config(const std::string& config_path = kDefaultConfigPath);
bool save_config(const OverlayConfig& cfg,
                 const std::string& config_dir = kDefaultConfigDir,
                 const std::string& config_path = kDefaultConfigPath);

// Scan <games_root>/*/game.ini and return sorted entries.
std::vector<GameEntry> scan_games(const std::string& games_root = kDefaultGamesRoot);

// Safely enable (language = th) or remove (Default) the language key in game.ini,
// preserving all other lines, comments, patches, and line endings byte-for-byte.
bool set_game_thai(const std::string& ini_path, bool enable_thai);

// If cfg.auto_apply_on_open is true, automatically enable language = th on every
// unconfigured game not explicitly listed in cfg.disabled_folders.
// Returns count of updated games.
int apply_auto_thai(std::vector<GameEntry>& games, const OverlayConfig& cfg);

// Apply Thai (enable=true) or reset to Default (enable=false) across all games.
// Updates cfg.disabled_folders accordingly. Returns count of modified files.
int set_all_games_thai(std::vector<GameEntry>& games, OverlayConfig& cfg, bool enable_thai);

} // namespace o2nth
