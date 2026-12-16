#define TESLA_INIT_IMPL
#include <tesla.hpp>

#include "ini_manager.hpp"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

std::string make_subtitle(const std::vector<o2nth::GameEntry>& games, int auto_applied) {
    size_t thai_cnt = 0;
    for (const auto& g : games) {
        if (g.is_thai()) ++thai_cnt;
    }
    char buf[96];
    if (auto_applied > 0) {
        std::snprintf(buf, sizeof(buf), "v1.0.0 | Thai: %zu/%zu (Auto +%d)",
                      thai_cnt, games.size(), auto_applied);
    } else {
        std::snprintf(buf, sizeof(buf), "v1.0.0 | Thai: %zu/%zu",
                      thai_cnt, games.size());
    }
    return std::string(buf);
}

class MainGui : public tsl::Gui {
public:
    explicit MainGui(bool sd_mounted) : m_sd_mounted(sd_mounted) {
        if (m_sd_mounted) {
            m_cfg = o2nth::load_config();
            m_games = o2nth::scan_games();
            m_auto_applied = o2nth::apply_auto_thai(m_games, m_cfg);
        }
    }

    virtual tsl::elm::Element* createUI() override {
        m_frame = new tsl::elm::OverlayFrame(
            "Ounce2NX Thai",
            m_sd_mounted ? make_subtitle(m_games, m_auto_applied) : "v1.0.0 | SD mount failed"
        );

        auto* list = new tsl::elm::List();
        if (!m_sd_mounted) {
            list->addItem(new tsl::elm::CategoryHeader("Error"));
            list->addItem(new tsl::elm::ListItem("Could not mount sdmc:", ""));
            m_frame->setContent(list);
            return m_frame;
        }

        // --- Global Controls ---
        list->addItem(new tsl::elm::CategoryHeader("Global Settings"));

        auto* auto_toggle = new tsl::elm::ToggleListItem(
            "Auto Thai on Open",
            m_cfg.auto_apply_on_open,
            "ON",
            "OFF"
        );
        auto_toggle->setStateChangedListener([this](bool state) {
            m_cfg.auto_apply_on_open = state;
            if (state) {
                int added = o2nth::apply_auto_thai(m_games, m_cfg);
                if (added > 0) {
                    syncGameToggles();
                }
            }
            o2nth::save_config(m_cfg);
            updateSubtitle(0);
        });
        list->addItem(auto_toggle);

        auto* enable_all = new tsl::elm::ListItem("Apply Thai to ALL Games", "th");
        enable_all->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                o2nth::set_all_games_thai(m_games, m_cfg, true);
                o2nth::save_config(m_cfg);
                syncGameToggles();
                updateSubtitle(0);
                return true;
            }
            return false;
        });
        list->addItem(enable_all);

        auto* reset_all = new tsl::elm::ListItem("Reset ALL to Default", "Off");
        reset_all->setClickListener([this](u64 keys) {
            if (keys & HidNpadButton_A) {
                o2nth::set_all_games_thai(m_games, m_cfg, false);
                o2nth::save_config(m_cfg);
                syncGameToggles();
                updateSubtitle(0);
                return true;
            }
            return false;
        });
        list->addItem(reset_all);

        // --- Per-Game List ---
        list->addItem(new tsl::elm::CategoryHeader("Ounce2NX Games (Restart game to apply)"));

        m_game_toggles.clear();
        if (m_games.empty()) {
            auto* empty_item = new tsl::elm::ListItem("No games found", "");
            list->addItem(empty_item);
            auto* hint_item = new tsl::elm::ListItem("/switch/ounce2nx/games/*/game.ini", "");
            list->addItem(hint_item);
        } else {
            m_game_toggles.reserve(m_games.size());
            for (size_t i = 0; i < m_games.size(); ++i) {
                const auto& g = m_games[i];
                auto* toggle = new tsl::elm::ToggleListItem(
                    g.display_name,
                    g.is_thai(),
                    "Thai (th)",
                    "Default"
                );
                toggle->setStateChangedListener([this, i](bool state) {
                    auto& game = m_games[i];
                    if (o2nth::set_game_thai(game.ini_path, state)) {
                        if (state) {
                            game.language = "th";
                            m_cfg.disabled_folders.erase(game.folder_name);
                        } else {
                            game.language.clear();
                            m_cfg.disabled_folders.insert(game.folder_name);
                        }
                        o2nth::save_config(m_cfg);
                    } else {
                        // Revert UI state if SD write failed
                        if (i < m_game_toggles.size()) {
                            m_game_toggles[i]->setState(game.is_thai());
                        }
                    }
                    updateSubtitle(0);
                });
                m_game_toggles.push_back(toggle);
                list->addItem(toggle);
            }
        }

        m_frame->setContent(list);
        return m_frame;
    }

private:
    void syncGameToggles() {
        for (size_t i = 0; i < m_games.size() && i < m_game_toggles.size(); ++i) {
            m_game_toggles[i]->setState(m_games[i].is_thai());
        }
    }

    void updateSubtitle(int auto_applied) {
        if (m_frame) {
            m_frame->setSubtitle(make_subtitle(m_games, auto_applied));
        }
    }

    bool m_sd_mounted = false;
    o2nth::OverlayConfig m_cfg;
    std::vector<o2nth::GameEntry> m_games;
    std::vector<tsl::elm::ToggleListItem*> m_game_toggles;
    tsl::elm::OverlayFrame* m_frame = nullptr;
    int m_auto_applied = 0;
};

class Ounce2NXThaiOverlay : public tsl::Overlay {
public:
    virtual void initServices() override {
        m_sd_mounted = (fsdevMountSdmc() == 0);
    }
    virtual void exitServices() override {
        if (m_sd_mounted) {
            fsdevUnmountDevice("sdmc");
            m_sd_mounted = false;
        }
    }
    virtual void onShow() override {}
    virtual void onHide() override {}

    virtual std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return initially<MainGui>(m_sd_mounted);
    }

private:
    bool m_sd_mounted = false;
};

} // namespace

int main(int argc, char** argv) {
    return tsl::loop<Ounce2NXThaiOverlay>(argc, argv);
}
