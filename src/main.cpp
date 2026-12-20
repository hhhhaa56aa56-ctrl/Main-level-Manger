#include <Geode/Geode.hpp>
#include <Geode/modify/LevelTools.hpp>

using namespace geode::prelude;

// -1 = "Default" (keep the original difficulty)
static int difficultyFromName(std::string const& s) {
    if (s == "Auto")         return 0;
    if (s == "Easy")         return 1;
    if (s == "Normal")       return 2;
    if (s == "Hard")         return 3;
    if (s == "Harder")       return 4;
    if (s == "Insane")       return 5;
    if (s == "Hard Demon")   return 6;
    if (s == "Easy Demon")   return 7;
    if (s == "Medium Demon") return 8;
    if (s == "Insane Demon") return 9;
    if (s == "Extreme Demon") return 10;
    return -1;
}

static void applyOverrides(GJGameLevel* level, int id) {
    if (!level || id < 1 || id > 22) return;
    auto* mod = Mod::get();

    // name
    auto name = mod->getSettingValue<std::string>(fmt::format("name-{}", id));
    if (!name.empty()) {
        level->m_levelName = name;
    }

    // difficulty face
    int diff = difficultyFromName(mod->getSettingValue<std::string>(fmt::format("diff-{}", id)));
    if (diff >= 0) {
        level->m_difficulty = static_cast<GJDifficulty>(diff);
        level->m_demon = diff >= 6;
        level->m_autoLevel = diff == 0;
    }

    // stars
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
