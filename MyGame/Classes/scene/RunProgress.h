#pragma once

#include <string>
#include <vector>

/// 单机冒险的跨战斗进度（角色、生命、金币、牌组、遗物）。
struct RunProgress {
    std::string characterId;
    int maxHealth = 70;
    int health = 70;
    int gold = 0;
    std::vector<std::string> deck;
    std::vector<bool> upgraded;
    std::vector<std::string> relics;
    std::vector<int> mapVisited;
    int mapCurrent = -1;
    int battlesFought = 0;
    // 宿傩手指的跨战斗击杀计数（宿傩专属遗物）。
    int sukunaFingerCount = 0;
    // 已进入战斗节点但尚未结算；继续游戏时直接回到这场战斗。
    bool pendingBattle = false;
    // 当前待结算的是精英战。
    bool pendingElite = false;
    // 当前待结算的是最终首领战。
    bool pendingBoss = false;
    // 战斗开始时的快照：失败重试或中途退出后再进入，都恢复到这场战斗开始前的状态。
    bool hasBattleSnapshot = false;
    int battleStartMaxHealth = 0;
    int battleStartHealth = 0;
    int battleStartGold = 0;
    int battleStartBattlesFought = 0;
    int battleStartSukunaFingerCount = 0;
    std::vector<std::string> battleStartDeck;
    std::vector<bool> battleStartUpgraded;
    std::vector<std::string> battleStartRelics;
    // 这场战斗已经抽到的敌人 id；重试时不再重新随机。
    std::vector<std::string> battleEnemyIds;

    void reset(const std::string& id, int hp, const std::vector<std::string>& startingDeck,
               const std::vector<std::string>& startingRelics) {
        characterId = id;
        maxHealth = hp;
        health = hp;
        gold = 0;
        deck = startingDeck;
        upgraded.assign(deck.size(), false);
        relics = startingRelics;
        mapVisited.clear();
        mapCurrent = -1;
        battlesFought = 0;
        sukunaFingerCount = 0;
        pendingBattle = false;
        pendingElite = false;
        pendingBoss = false;
        clearBattleStart();
    }

    void captureBattleStart(const std::vector<std::string>& enemyIds) {
        hasBattleSnapshot = true;
        battleStartMaxHealth = maxHealth;
        battleStartHealth = health;
        battleStartGold = gold;
        battleStartBattlesFought = battlesFought;
        battleStartSukunaFingerCount = sukunaFingerCount;
        battleStartDeck = deck;
        battleStartUpgraded = upgraded;
        battleStartRelics = relics;
        battleEnemyIds = enemyIds;
    }

    void restoreBattleStart() {
        if (!hasBattleSnapshot) return;
        maxHealth = battleStartMaxHealth;
        health = battleStartHealth;
        gold = battleStartGold;
        battlesFought = battleStartBattlesFought;
        sukunaFingerCount = battleStartSukunaFingerCount;
        deck = battleStartDeck;
        upgraded = battleStartUpgraded;
        relics = battleStartRelics;
    }

    void clearBattleStart() {
        hasBattleSnapshot = false;
        battleStartMaxHealth = 0;
        battleStartHealth = 0;
        battleStartGold = 0;
        battleStartBattlesFought = 0;
        battleStartSukunaFingerCount = 0;
        battleStartDeck.clear();
        battleStartUpgraded.clear();
        battleStartRelics.clear();
        battleEnemyIds.clear();
    }
};

inline RunProgress& runProgress() {
    static RunProgress progress;
    return progress;
}
