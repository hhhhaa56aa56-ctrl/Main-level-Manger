#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/BoomScrollLayer.hpp>

using namespace geode::prelude;

// ---------------------------------------------------------------
// Name / difficulty face / stars
// ---------------------------------------------------------------

// -1 = "Default" (keep the original difficulty)
static int difficultyFromName(std::string const& s) {
    if (s == "Auto")          return 0;
    if (s == "Easy")          return 1;
    if (s == "Normal")        return 2;
    if (s == "Hard")          return 3;
    if (s == "Harder")        return 4;
    if (s == "Insane")        return 5;
    if (s == "Hard Demon")    return 6;
    if (s == "Easy Demon")    return 7;
    if (s == "Medium Demon")  return 8;
    if (s == "Insane Demon")  return 9;
    if (s == "Extreme Demon") return 10;
    return -1;
}

static void applyOverrides(GJGameLevel* level, int id) {
    if (!level || id < 1 || id > 22) return;
    auto* mod = Mod::get();

    auto name = mod->getSettingValue<std::string>(fmt::format("name-{}", id));
    if (!name.empty()) {
        level->m_levelName = name;
    }

    int diff = difficultyFromName(mod->getSettingValue<std::string>(fmt::format("diff-{}", id)));
    if (diff >= 0) {
        level->m_difficulty = static_cast<GJDifficulty>(diff);
        level->m_demon = diff >= 6;
        level->m_autoLevel = diff == 0;
    }

    auto stars = mod->getSettingValue<int64_t>(fmt::format("stars-{}", id));
    if (stars >= 0) {
        level->m_stars = static_cast<int>(stars);
    }
}

class $modify(LevelTools) {
    static GJGameLevel* getLevel(int levelID, bool dontGetLevelString) {
        auto level = LevelTools::getLevel(levelID, dontGetLevelString);
        applyOverrides(level, levelID);
        return level;
    }
};

// ---------------------------------------------------------------
// Which main levels appear in the level select screen
// ---------------------------------------------------------------

static bool isMainLevelId(int id) {
    return id >= 1 && id <= 22;
}

static bool isLevelHidden(int id) {
    if (!isMainLevelId(id)) return false;
    return !Mod::get()->getSettingValue<bool>(fmt::format("show-{}", id));
}

class $modify(BoomScrollLayer) {
    static BoomScrollLayer* create(
        CCArray* pages, int offset, bool looped,
        CCArray* dynamicObjects, DynamicScrollDelegate* delegate
    ) {
        // only touch the scroll layer created for the main levels screen
        if (dynamicObjects && delegate && exact_cast<LevelSelectLayer*>(delegate)) {
            int total = static_cast<int>(dynamicObjects->count());
            int hidden = 0;
            int hiddenBefore = 0;
            int visibleMain = 0;

            for (int i = 0; i < total; ++i) {
                auto level = typeinfo_cast<GJGameLevel*>(dynamicObjects->objectAtIndex(i));
                if (!level) continue;
                int id = level->m_levelID.value();
                if (isLevelHidden(id)) {
                    ++hidden;
                    if (i < offset) ++hiddenBefore;
                }
                else if (isMainLevelId(id)) {
                    ++visibleMain;
                }
            }

            // never hide everything (the screen would be empty)
            if (hidden > 0 && visibleMain > 0) {
                for (int i = total - 1; i >= 0; --i) {
                    auto level = typeinfo_cast<GJGameLevel*>(dynamicObjects->objectAtIndex(i));
                    if (level && isLevelHidden(level->m_levelID.value())) {
                        dynamicObjects->removeObjectAtIndex(i);
                    }
                }
                int newCount = static_cast<int>(dynamicObjects->count());
                offset = std::clamp(offset - hiddenBefore, 0, std::max(newCount - 1, 0));
            }
        }
        return BoomScrollLayer::create(pages, offset, looped, dynamicObjects, delegate);
    }
};
