#include "scene/RunSave.h"

#include <algorithm>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "platform/CCFileUtils.h"
#include "scene/RunProgress.h"

USING_NS_CC;

namespace {

std::string joinStrings(const std::vector<std::string>& values) {
    std::string result;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i > 0) result += ",";
        result += values[i];
    }
    return result;
}

std::string joinInts(const std::vector<int>& values) {
    std::string result;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i > 0) result += ",";
        result += std::to_string(values[i]);
    }
    return result;
}

std::string joinBools(const std::vector<bool>& values) {
    std::string result;
    for (size_t i = 0; i < values.size(); ++i) {
        if (i > 0) result += ",";
        result += values[i] ? "1" : "0";
    }
    return result;
}

std::vector<std::string> split(const std::string& text) {
    std::vector<std::string> result;
    if (text.empty()) return result;
    std::istringstream stream(text);
    std::string item;
    while (std::getline(stream, item, ',')) {
        if (!item.empty()) result.push_back(item);
    }
    return result;
}

std::map<std::string, std::string> parseLines(const std::string& text) {
    std::map<std::string, std::string> values;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t pos = line.find('=');
        if (pos == std::string::npos) continue;
        values[line.substr(0, pos)] = line.substr(pos + 1);
    }
    return values;
}

int toInt(const std::map<std::string, std::string>& values,
          const std::string& key, int fallback = 0) {
    const auto it = values.find(key);
    if (it == values.end()) return fallback;
    try {
        return std::stoi(it->second);
    } catch (...) {
        return fallback;
    }
}

std::string toText(const std::map<std::string, std::string>& values,
                   const std::string& key) {
    const auto it = values.find(key);
    return it == values.end() ? std::string() : it->second;
}

}  // namespace

std::string RunSave::path() {
    return FileUtils::getInstance()->getWritablePath() + "run_save.txt";
}

bool RunSave::save(const RunProgress& progress) {
    if (progress.characterId.empty() || progress.deck.empty()) {
        return false;
    }

    std::ostringstream out;
    out << "version=1\n";
    out << "characterId=" << progress.characterId << "\n";
    out << "maxHealth=" << progress.maxHealth << "\n";
    out << "health=" << progress.health << "\n";
    out << "gold=" << progress.gold << "\n";
    out << "battlesFought=" << progress.battlesFought << "\n";
    out << "sukunaFingerCount=" << progress.sukunaFingerCount << "\n";
    out << "pendingBattle=" << (progress.pendingBattle ? 1 : 0) << "\n";
    out << "pendingElite=" << (progress.pendingElite ? 1 : 0) << "\n";
    out << "pendingBoss=" << (progress.pendingBoss ? 1 : 0) << "\n";
    out << "hasBattleSnapshot=" << (progress.hasBattleSnapshot ? 1 : 0) << "\n";
    out << "battleStartMaxHealth=" << progress.battleStartMaxHealth << "\n";
    out << "battleStartHealth=" << progress.battleStartHealth << "\n";
    out << "battleStartGold=" << progress.battleStartGold << "\n";
    out << "battleStartBattlesFought=" << progress.battleStartBattlesFought << "\n";
    out << "battleStartSukunaFingerCount=" << progress.battleStartSukunaFingerCount << "\n";
    out << "battleStartDeck=" << joinStrings(progress.battleStartDeck) << "\n";
    out << "battleStartUpgraded=" << joinBools(progress.battleStartUpgraded) << "\n";
    out << "battleStartRelics=" << joinStrings(progress.battleStartRelics) << "\n";
    out << "battleEnemyIds=" << joinStrings(progress.battleEnemyIds) << "\n";
    out << "mapCurrent=" << progress.mapCurrent << "\n";
    out << "mapVisited=" << joinInts(progress.mapVisited) << "\n";
    out << "deck=" << joinStrings(progress.deck) << "\n";
    out << "upgraded=" << joinBools(progress.upgraded) << "\n";
    out << "relics=" << joinStrings(progress.relics) << "\n";
    return FileUtils::getInstance()->writeStringToFile(out.str(), path());
}

bool RunSave::load(RunProgress& progress) {
    const std::string text = FileUtils::getInstance()->getStringFromFile(path());
    if (text.empty()) return false;

    const auto values = parseLines(text);
    if (toInt(values, "version", 0) != 1) return false;

    RunProgress loaded;
    loaded.characterId = toText(values, "characterId");
    loaded.maxHealth = toInt(values, "maxHealth", 0);
    loaded.health = toInt(values, "health", 0);
    loaded.gold = toInt(values, "gold", 0);
    loaded.battlesFought = toInt(values, "battlesFought", 0);
    loaded.sukunaFingerCount = toInt(values, "sukunaFingerCount", 0);
    loaded.pendingBattle = toInt(values, "pendingBattle", 0) != 0;
    loaded.pendingElite = toInt(values, "pendingElite", 0) != 0;
    loaded.pendingBoss = toInt(values, "pendingBoss", 0) != 0;
    loaded.hasBattleSnapshot = toInt(values, "hasBattleSnapshot", 0) != 0;
    loaded.battleStartMaxHealth = toInt(values, "battleStartMaxHealth", 0);
    loaded.battleStartHealth = toInt(values, "battleStartHealth", 0);
    loaded.battleStartGold = toInt(values, "battleStartGold", 0);
    loaded.battleStartBattlesFought = toInt(values, "battleStartBattlesFought", 0);
    loaded.battleStartSukunaFingerCount = toInt(values, "battleStartSukunaFingerCount", 0);
    loaded.battleStartDeck = split(toText(values, "battleStartDeck"));
    loaded.battleStartRelics = split(toText(values, "battleStartRelics"));
    loaded.battleEnemyIds = split(toText(values, "battleEnemyIds"));
    loaded.mapCurrent = toInt(values, "mapCurrent", -1);
    loaded.deck = split(toText(values, "deck"));
    loaded.relics = split(toText(values, "relics"));

    // 旧版本曾有一次误删初始遗物；读取旧档时补回对应角色的初始遗物。
    const std::string starterRelic = loaded.characterId == "sukuna"
        ? "sukuna_finger"
        : (loaded.characterId == "milk_dragon" ? "milk_egg" : "");
    if (!starterRelic.empty() &&
        std::find(loaded.relics.begin(), loaded.relics.end(), starterRelic) ==
            loaded.relics.end()) {
        loaded.relics.insert(loaded.relics.begin(), starterRelic);
    }

    for (const std::string& value : split(toText(values, "mapVisited"))) {
        try {
            loaded.mapVisited.push_back(std::stoi(value));
        } catch (...) {
            // ignore a malformed node id
        }
    }

    const std::vector<std::string> upgraded = split(toText(values, "upgraded"));
    loaded.upgraded.assign(loaded.deck.size(), false);
    for (size_t i = 0; i < upgraded.size() && i < loaded.upgraded.size(); ++i) {
        loaded.upgraded[i] = upgraded[i] == "1";
    }

    const std::vector<std::string> snapshotUpgraded =
        split(toText(values, "battleStartUpgraded"));
    loaded.battleStartUpgraded.assign(loaded.battleStartDeck.size(), false);
    for (size_t i = 0; i < snapshotUpgraded.size() &&
                       i < loaded.battleStartUpgraded.size(); ++i) {
        loaded.battleStartUpgraded[i] = snapshotUpgraded[i] == "1";
    }
    if (loaded.hasBattleSnapshot &&
        (!loaded.pendingBattle || loaded.battleStartHealth <= 0 ||
         loaded.battleStartDeck.empty() || loaded.battleEnemyIds.empty())) {
        loaded.clearBattleStart();
    }

    if (loaded.characterId.empty() || loaded.deck.empty() ||
        loaded.maxHealth <= 0 || loaded.health <= 0 ||
        loaded.health > loaded.maxHealth) {
        return false;
    }

    progress = loaded;
    return true;
}

bool RunSave::exists() {
    RunProgress temporary;
    return load(temporary);
}

void RunSave::clear() {
    FileUtils::getInstance()->removeFile(path());
}
