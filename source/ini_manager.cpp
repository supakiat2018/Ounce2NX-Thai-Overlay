#include "ini_manager.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR_OP(p) _mkdir(p)
#else
#define MKDIR_OP(p) mkdir(p, 0777)
#endif

namespace o2nth {

namespace {

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

bool read_file_all(const std::string& path, std::string& out) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    if (std::fseek(f, 0, SEEK_END) != 0) {
        std::fclose(f);
        return false;
    }
    long sz = std::ftell(f);
    if (sz < 0) {
        std::fclose(f);
        return false;
    }
    std::rewind(f);
    out.resize(static_cast<size_t>(sz));
    if (sz > 0) {
        size_t got = std::fread(out.data(), 1, static_cast<size_t>(sz), f);
        if (got != static_cast<size_t>(sz)) {
            std::fclose(f);
            return false;
        }
    }
    std::fclose(f);
    return true;
}

bool write_file_atomic(const std::string& path, const std::string& data) {
    const std::string tmp = path + ".tmp";
    const std::string bak = path + ".o2nbak";

    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    if (!data.empty()) {
        size_t written = std::fwrite(data.data(), 1, data.size(), f);
        if (written != data.size()) {
            std::fclose(f);
            std::remove(tmp.c_str());
            return false;
        }
    }
    if (std::fflush(f) != 0 || std::fclose(f) != 0) {
        std::remove(tmp.c_str());
        return false;
    }

    // Check if destination already exists
    struct stat st {};
    bool dst_exists = (stat(path.c_str(), &st) == 0);

    if (!dst_exists) {
        if (std::rename(tmp.c_str(), path.c_str()) == 0) {
            return true;
        }
        std::remove(tmp.c_str());
        return false;
    }

    // Safe 3-step swap for FAT32/Windows where rename() fails if target exists
    std::remove(bak.c_str());
    if (std::rename(path.c_str(), bak.c_str()) != 0) {
        std::remove(tmp.c_str());
        return false;
    }
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        // Restore original on failure
        std::rename(bak.c_str(), path.c_str());
        std::remove(tmp.c_str());
        return false;
    }
    std::remove(bak.c_str());
    return true;
}

struct LinePiece {
    std::string text;   // without \r or \n
    std::string eol;    // "\r\n", "\n", or ""
};

std::vector<LinePiece> split_lines_preserve_eol(const std::string& content, std::string& default_eol) {
    std::vector<LinePiece> lines;
    size_t crlf_count = 0;
    size_t lf_count = 0;
    size_t i = 0;
    while (i < content.size()) {
        size_t start = i;
        while (i < content.size() && content[i] != '\n' && content[i] != '\r') {
            ++i;
        }
        std::string txt = content.substr(start, i - start);
        std::string eol;
        if (i < content.size() && content[i] == '\r') {
            if (i + 1 < content.size() && content[i + 1] == '\n') {
                eol = "\r\n";
                i += 2;
                ++crlf_count;
            } else {
                eol = "\r";
                ++i;
            }
        } else if (i < content.size() && content[i] == '\n') {
            eol = "\n";
            ++i;
            ++lf_count;
        }
        lines.push_back({std::move(txt), std::move(eol)});
    }
    default_eol = (crlf_count > lf_count) ? "\r\n" : "\n";
    return lines;
}

bool parse_kv_line(const std::string& line, std::string& key_out, std::string& val_out) {
    std::string t = trim(line);
    if (t.empty() || t[0] == '#' || t[0] == ';' || t[0] == '[') return false;
    size_t eq = t.find('=');
    if (eq == std::string::npos) return false;
    key_out = trim(t.substr(0, eq));
    val_out = trim(t.substr(eq + 1));
    return !key_out.empty();
}

void parse_game_ini_fields(const std::string& content, std::string& name_out, std::string& lang_out) {
    std::string dummy_eol;
    auto lines = split_lines_preserve_eol(content, dummy_eol);
    for (const auto& lp : lines) {
        std::string k, v;
        if (!parse_kv_line(lp.text, k, v)) continue;
        if (k == "name" && name_out.empty()) {
            name_out = v;
        } else if (k == "language") {
            lang_out = v;
        }
    }
}

} // namespace

bool ensure_dir(const std::string& path) {
    if (path.empty()) return false;
    std::string cur;
    size_t i = 0;
    // Preserve drive or sdmc: prefix (e.g. "sdmc:/" or "C:/" or "C:\")
    size_t colon = path.find(':');
    if (colon != std::string::npos) {
        i = colon + 1;
        if (i < path.size() && (path[i] == '/' || path[i] == '\\')) {
            ++i;
        }
        cur = path.substr(0, i);
    } else if (path[0] == '/' || path[0] == '\\') {
        cur = "/";
        i = 1;
    }

    while (i < path.size()) {
        while (i < path.size() && (path[i] == '/' || path[i] == '\\')) ++i;
        size_t start = i;
        while (i < path.size() && path[i] != '/' && path[i] != '\\') ++i;
        if (i > start) {
            if (!cur.empty() && cur.back() != '/' && cur.back() != '\\') {
                cur.push_back('/');
            }
            cur += path.substr(start, i - start);
            struct stat st {};
            if (stat(cur.c_str(), &st) != 0) {
                if (MKDIR_OP(cur.c_str()) != 0) {
                    if (stat(cur.c_str(), &st) != 0) return false;
                }
            }
        }
    }
    return true;
}

OverlayConfig load_config(const std::string& config_path) {
    OverlayConfig cfg;
    std::string content;
    if (!read_file_all(config_path, content)) {
        return cfg; // Default: auto_apply_on_open = true, empty disabled_folders
    }
    std::string dummy_eol;
    auto lines = split_lines_preserve_eol(content, dummy_eol);
    for (const auto& lp : lines) {
        std::string k, v;
        if (!parse_kv_line(lp.text, k, v)) continue;
        if (k == "auto_apply_on_open") {
            cfg.auto_apply_on_open = (v == "1" || v == "true" || v == "on" || v == "yes");
        } else if (k == "disabled" && !v.empty()) {
            cfg.disabled_folders.insert(v);
        }
    }
    return cfg;
}

bool save_config(const OverlayConfig& cfg,
                 const std::string& config_dir,
                 const std::string& config_path) {
    if (!ensure_dir(config_dir)) return false;
    std::string out = "# Ounce2NX-Thai-Overlay configuration\n";
    out += "auto_apply_on_open = ";
    out += (cfg.auto_apply_on_open ? "on\n" : "off\n");
    for (const auto& folder : cfg.disabled_folders) {
        out += "disabled = " + folder + "\n";
    }
    return write_file_atomic(config_path, out);
}

std::vector<GameEntry> scan_games(const std::string& games_root) {
    std::vector<GameEntry> result;
    DIR* dir = opendir(games_root.c_str());
    if (!dir) return result;

    while (struct dirent* ent = readdir(dir)) {
        if (std::strcmp(ent->d_name, ".") == 0 || std::strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        std::string folder = ent->d_name;
        std::string game_dir = games_root + "/" + folder;
        struct stat st {};
        if (stat(game_dir.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {
            continue;
        }
        std::string ini_path = game_dir + "/game.ini";
        std::string content;
        if (!read_file_all(ini_path, content)) {
            continue;
        }
        GameEntry g;
        g.folder_name = folder;
        g.ini_path = ini_path;
        parse_game_ini_fields(content, g.display_name, g.language);
        if (g.display_name.empty()) {
            g.display_name = folder;
        }
        result.push_back(std::move(g));
    }
    closedir(dir);

    std::sort(result.begin(), result.end(), [](const GameEntry& a, const GameEntry& b) {
        return a.display_name < b.display_name;
    });
    return result;
}

bool set_game_thai(const std::string& ini_path, bool enable_thai) {
    std::string content;
    if (!read_file_all(ini_path, content)) return false;

    std::string default_eol = "\n";
    auto lines = split_lines_preserve_eol(content, default_eol);

    std::vector<LinePiece> out_lines;
    out_lines.reserve(lines.size() + 1);

    bool found_lang = false;
    bool changed = false;

    for (const auto& lp : lines) {
        std::string k, v;
        if (parse_kv_line(lp.text, k, v) && k == "language") {
            if (enable_thai) {
                if (!found_lang) {
                    found_lang = true;
                    std::string target = "language = th";
                    if (lp.text != target) changed = true;
                    out_lines.push_back({target, lp.eol.empty() ? default_eol : lp.eol});
                } else {
                    // Drop duplicate language line
                    changed = true;
                }
            } else {
                // Remove language line for Default
                changed = true;
            }
            continue;
        }
        out_lines.push_back(lp);
    }

    if (enable_thai && !found_lang) {
        // Insert right after title_id = ..., else after name = ..., else at top
        size_t insert_idx = 0;
        bool anchored = false;
        for (size_t idx = 0; idx < out_lines.size(); ++idx) {
            std::string k, v;
            if (parse_kv_line(out_lines[idx].text, k, v)) {
                if (k == "title_id") {
                    insert_idx = idx + 1;
                    anchored = true;
                    break;
                }
                if (k == "name" && !anchored) {
                    insert_idx = idx + 1;
                }
            }
        }
        // Make sure the preceding line ends with an EOL if inserting after the last line
        if (insert_idx > 0 && out_lines[insert_idx - 1].eol.empty()) {
            out_lines[insert_idx - 1].eol = default_eol;
        }
        out_lines.insert(out_lines.begin() + static_cast<std::ptrdiff_t>(insert_idx),
                         LinePiece{"language = th", default_eol});
        changed = true;
    }

    if (!changed) return true;

    std::string rebuilt;
    rebuilt.reserve(content.size() + 32);
    for (const auto& lp : out_lines) {
        rebuilt += lp.text;
        rebuilt += lp.eol;
    }
    return write_file_atomic(ini_path, rebuilt);
}

int apply_auto_thai(std::vector<GameEntry>& games, const OverlayConfig& cfg) {
    if (!cfg.auto_apply_on_open) return 0;
    int updated = 0;
    for (auto& g : games) {
        if (!g.is_thai() && g.language.empty() && cfg.disabled_folders.count(g.folder_name) == 0) {
            if (set_game_thai(g.ini_path, true)) {
                g.language = "th";
                ++updated;
            }
        }
    }
    return updated;
}

int set_all_games_thai(std::vector<GameEntry>& games, OverlayConfig& cfg, bool enable_thai) {
    int updated = 0;
    for (auto& g : games) {
        if (enable_thai) {
            cfg.disabled_folders.erase(g.folder_name);
            if (!g.is_thai()) {
                if (set_game_thai(g.ini_path, true)) {
                    g.language = "th";
                    ++updated;
                }
            }
        } else {
            cfg.disabled_folders.insert(g.folder_name);
            if (!g.language.empty()) {
                if (set_game_thai(g.ini_path, false)) {
                    g.language.clear();
                    ++updated;
                }
            }
        }
    }
    return updated;
}

} // namespace o2nth
