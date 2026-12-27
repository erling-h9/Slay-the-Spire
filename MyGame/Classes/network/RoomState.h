#pragma once

#include <array>
#include <string>
#include <vector>

namespace net {

enum class Phase { Lobby, Map, Fighting, CardReward, RelicReward, Rest, Won, Lost };

struct MapNodeView {
    int id = -1;
    int type = 0; // 0 战斗，1 精英，2 休息，3 宝箱，4 首领
    int x = 0;
    int y = 0;
    std::vector<int> next;
};

struct HandCard {
    std::string id, name, effect;
    int cost = 0;
};

struct PlayerView {
    int hero = 0;
    bool ready = false;
    int hp = 0, maxHp = 0, block = 0, energy = 0, draw = 0, discard = 0;
    std::string status;  // 供界面显示的姿态、遗物与状态
    std::vector<HandCard> hand;
    std::vector<std::string> deck;
    std::vector<bool> upgraded;
    std::vector<std::string> relics;
    std::vector<std::string> cardRewards;
    bool rewardChosen = false;
    int sukunaFingerCount = 0;
};

struct RoomState {
    Phase phase = Phase::Lobby;
    int revision = 0;
    std::array<PlayerView, 2> players;
    int round = 0, active = 0;
    std::string enemy, intent, enemyStatus;
    int enemyHp = 0, enemyMaxHp = 0, enemyBlock = 0;
    std::vector<std::string> log;  // 从旧到新，保留最近 12 条
    std::vector<MapNodeView> map;
    int mapCurrent = -1;
    std::vector<int> mapOptions;
    std::vector<std::string> relicRewards;
    int rewardNodeType = -1;
    int rewardChooser = -1;
};

// 角色编号 0、1，由 CoopBattle.cpp 提供展示文本。
std::string heroName(int hero);
std::string heroDescription(int hero);
}  // namespace net
