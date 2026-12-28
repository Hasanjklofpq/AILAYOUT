#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <random>
#include <vector>

using namespace geode::prelude;

// Standard GD Object IDs
namespace ObjID {
    constexpr int BLOCK = 1;
    constexpr int SPIKE = 8;
    constexpr int SMALL_SPIKE = 39;
    constexpr int YELLOW_PAD = 35;
    constexpr int YELLOW_ORB = 36;
    constexpr int BLUE_ORB = 84;
    constexpr int CUBE_PORTAL = 12;
    constexpr int SHIP_PORTAL = 13;
    constexpr int BALL_PORTAL = 47;
    constexpr int WAVE_PORTAL = 660;
}

class $modify(AILayoutEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        // Add "AI" button to the top-right editor menu bar
        auto menu = this->getChildByID("editor-buttons-menu");
        if (!menu) {
            menu = this->getChildByID("settings-menu");
        }

        if (menu) {
            auto spr = ButtonSprite::create("AI", 36, true, "goldFont.fnt", "GJ_button_01.png", 30.f, 0.7f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(AILayoutEditorUI::onGenerateLayout)
            );
            btn->setID("ai-layout-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }

        return true;
    }

    void placeObj(int id, float x, float y, float rotation = 0.f) {
        if (!m_editorLayer) return;
        auto obj = m_editorLayer->createObject(id, {x, y}, true);
        if (obj) {
            obj->setRotation(rotation);
            m_editorLayer->addSpecial(obj);
        }
    }

    void onGenerateLayout(CCObject*) {
        if (!m_editorLayer) return;

        int totalBlocks = static_cast<int>(Mod::get()->getSettingValue<int64_t>("length-blocks"));
        int diff = static_cast<int>(Mod::get()->getSettingValue<int64_t>("difficulty"));
        bool usePortals = Mod::get()->getSettingValue<bool>("switch-gamemodes");

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> patternDist(0, 4);
        std::uniform_int_distribution<> portalDist(0, 3);

        // Start slightly ahead of the camera center
        constexpr float GRID = 30.f;
        float startX = 300.f;
        if (auto gameLayer = m_editorLayer->m_objectLayer) {
            startX = std::max(300.f, std::round((-gameLayer->getPositionX() + 180.f) / GRID) * GRID);
        }
        float baseY = 105.f; // Ground level + 1/2 block

        int currentMode = 0; // 0: Cube, 1: Ship, 2: Ball, 3: Wave
        int placedCount = 0;

        for (int i = 0; i < totalBlocks; ) {
            float curX = startX + (i * GRID);

            // Switch gamemode every ~22 blocks if enabled
            if (usePortals && i > 0 && i % 22 == 0) {
                currentMode = portalDist(gen);
                int portalId = ObjID::CUBE_PORTAL;
                if (currentMode == 1) portalId = ObjID::SHIP_PORTAL;
                else if (currentMode == 2) portalId = ObjID::BALL_PORTAL;
                else if (currentMode == 3) portalId = ObjID::WAVE_PORTAL;

                placeObj(portalId, curX, baseY + GRID * 2.5f);
                placedCount++;
                i += 4;
                continue;
            }

            if (currentMode == 0) { // CUBE AI patterns
                int pat = patternDist(gen);
                if (pat == 0) {
                    // Spike jump
                    int spikes = (diff >= 4) ? 3 : ((diff >= 2) ? 2 : 1);
                    for (int s = 0; s < spikes; s++) {
                        placeObj(ObjID::SPIKE, curX + (s * GRID), baseY);
                        placedCount++;
                    }
                    i += spikes + (diff >= 4 ? 4 : 5);
                } else if (pat == 1) {
                    // Elevated platform + jump
                    int len = 3;
                    for (int b = 0; b < len; b++) {
                        placeObj(ObjID::BLOCK, curX + (b * GRID), baseY + GRID);
                        placedCount++;
                    }
                    if (diff >= 3) {
                        placeObj(ObjID::SPIKE, curX + GRID, baseY + GRID * 2.f);
                        placedCount++;
                    }
                    i += len + 3;
                } else if (pat == 2) {
                    // Pad bounce onto block
                    placeObj(ObjID::YELLOW_PAD, curX, baseY - 12.f);
                    placeObj(ObjID::BLOCK, curX + GRID * 3.f, baseY + GRID * 2.f);
                    placeObj(ObjID::BLOCK, curX + GRID * 4.f, baseY + GRID * 2.f);
                    placedCount += 3;
                    i += 6;
                } else if (pat == 3) {
                    // Orb jump over spikes
                    placeObj(ObjID::SPIKE, curX, baseY);
                    placeObj(ObjID::SPIKE, curX + GRID, baseY);
                    placeObj(ObjID::YELLOW_ORB, curX + GRID * 0.5f, baseY + GRID * 1.5f);
                    placeObj(ObjID::SPIKE, curX + GRID * 2.f, baseY);
                    placedCount += 4;
                    i += 5;
                } else {
                    // Simple staircase
                    placeObj(ObjID::BLOCK, curX, baseY);
                    placeObj(ObjID::BLOCK, curX + GRID * 2.f, baseY + GRID);
                    placeObj(ObjID::BLUE_ORB, curX + GRID * 4.f, baseY + GRID * 2.5f);
                    placedCount += 3;
                    i += 6;
                }
            } else if (currentMode == 1) { // SHIP corridor
                int gap = (diff >= 4) ? 4 : 6;
                int floorH = (i / 3) % 3;
                placeObj(ObjID::BLOCK, curX, baseY + floorH * GRID);
                placeObj(ObjID::SPIKE, curX, baseY + (floorH + 1) * GRID);
                placeObj(ObjID::BLOCK, curX, baseY + (floorH + gap) * GRID);
                placeObj(ObjID::SPIKE, curX, baseY + (floorH + gap - 1) * GRID, 180.f);
                placedCount += 4;
                i += 2;
            } else if (currentMode == 2) { // BALL gravity flip timing
                placeObj(ObjID::BLOCK, curX, baseY);
                placeObj(ObjID::BLOCK, curX, baseY + GRID * 4.f);
                placeObj(ObjID::SPIKE, curX + GRID, baseY);
                placeObj(ObjID::BLUE_ORB, curX + GRID * 2.f, baseY + GRID * 2.f);
                placedCount += 4;
                i += 4;
            } else { // WAVE zigzag
                int offset = (i % 4 == 0) ? 0 : 2;
                placeObj(ObjID::BLOCK, curX, baseY + offset * GRID);
                placeObj(ObjID::BLOCK, curX, baseY + (offset + 3 + (diff <= 2 ? 1 : 0)) * GRID);
                placedCount += 2;
                i += 2;
            }
        }

        m_editorLayer->updateObjectSection(nullptr);
        Notification::create(
            fmt::format("AI placed {} objects!", placedCount),
            NotificationIcon::Success
        )->show();
    }
};
