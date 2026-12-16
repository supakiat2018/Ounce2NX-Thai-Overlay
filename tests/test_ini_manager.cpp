#include "../source/ini_manager.hpp"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <string>

static std::string slurp(const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "rb");
    assert(f != nullptr);
    std::fseek(f, 0, SEEK_END);
    long sz = std::ftell(f);
    std::rewind(f);
    std::string s(static_cast<size_t>(sz), '\0');
    if (sz > 0) {
        size_t n = std::fread(s.data(), 1, static_cast<size_t>(sz), f);
        assert(n == static_cast<size_t>(sz));
    }
    std::fclose(f);
    return s;
}

static void spit(const std::string& path, const std::string& data) {
    FILE* f = std::fopen(path.c_str(), "wb");
    assert(f != nullptr);
    if (!data.empty()) {
        size_t n = std::fwrite(data.data(), 1, data.size(), f);
        assert(n == data.size());
    }
    std::fclose(f);
}

int main(int argc, char** argv) {
    assert(argc >= 3);
    std::string ref_ini = argv[1];
    std::string tmp_root = argv[2];

    std::string orig_bytes = slurp(ref_ini);
    assert(orig_bytes.size() == 18078);

    std::string games_root = tmp_root + "/games";
    std::string cfg_dir = tmp_root + "/config";
    std::string cfg_path = cfg_dir + "/config.ini";

    assert(o2nth::ensure_dir(games_root + "/bananza"));
    assert(o2nth::ensure_dir(games_root + "/game2"));
    assert(o2nth::ensure_dir(games_root + "/game3"));

    // 1. Copy real original Donkey Kong Bananza game.ini
    std::string ini1 = games_root + "/bananza/game.ini";
    spit(ini1, orig_bytes);

    // 2. Game with CRLF and existing language = en-US + duplicate
    std::string ini2 = games_root + "/game2/game.ini";
    spit(ini2, "name = Mario Test\r\ntitle_id = 0x0100000000000002\r\nlanguage = en-US\r\nlanguage = ja\r\noption = a on A\r\n");

    // 3. Game without language (will be auto-applied)
    std::string ini3 = games_root + "/game3/game.ini";
    spit(ini3, "# header comment\nname = Zelda Test\ntitle_id = 0x0100000000000003\n");

    // Test 1: Default config has auto_apply_on_open = true
    auto cfg = o2nth::load_config(cfg_path);
    assert(cfg.auto_apply_on_open == true);
    assert(cfg.disabled_folders.empty());

    // Test 2: Scan + Auto-Apply enables Thai on unconfigured games (bananza & game3), keeps game2=en-US untouched by auto
    auto games = o2nth::scan_games(games_root);
    assert(games.size() == 3);
    int auto_cnt = o2nth::apply_auto_thai(games, cfg);
    assert(auto_cnt == 2); // bananza + game3

    // Verify bananza now has language = th right after title_id
    std::string b_th = slurp(ini1);
    assert(b_th.find("title_id = 0x01001cd475d56000\nlanguage = th\n") != std::string::npos);

    // Test 3: Disabling bananza restores exact byte-for-byte original 18,078 bytes!
    assert(o2nth::set_game_thai(ini1, false));
    std::string b_restored = slurp(ini1);
    assert(b_restored == orig_bytes);

    // Persist disabled state in config and verify reload + re-apply does NOT re-enable bananza
    cfg.disabled_folders.insert("bananza");
    assert(o2nth::save_config(cfg, cfg_dir, cfg_path));
    auto cfg2 = o2nth::load_config(cfg_path);
    assert(cfg2.auto_apply_on_open == true);
    assert(cfg2.disabled_folders.count("bananza") == 1);

    auto games2 = o2nth::scan_games(games_root);
    int auto_cnt2 = o2nth::apply_auto_thai(games2, cfg2);
    assert(auto_cnt2 == 0);
    assert(slurp(ini1) == orig_bytes);

    // Test 4: Apply Thai to ALL sets all 3 games (including deduping game2 with CRLF preserved)
    int all_on = o2nth::set_all_games_thai(games2, cfg2, true);
    assert(all_on == 2); // bananza + game2 (game3 already th)
    assert(cfg2.disabled_folders.empty());
    std::string g2_th = slurp(ini2);
    assert(g2_th == "name = Mario Test\r\ntitle_id = 0x0100000000000002\r\nlanguage = th\r\noption = a on A\r\n");

    // Test 5: Reset ALL to Default restores bananza byte-for-byte again
    int all_off = o2nth::set_all_games_thai(games2, cfg2, false);
    assert(all_off == 3);
    assert(slurp(ini1) == orig_bytes);
    assert(cfg2.disabled_folders.size() == 3);

    std::cout << "ALL 5 UNIT TESTS PASSED (exact byte-for-byte preservation verified on 18,078-byte game.ini)!" << std::endl;
    return 0;
}
