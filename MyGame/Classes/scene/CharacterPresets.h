#pragma once

#include <random>
#include <string>
#include <random>
#include <vector>

#include "cocos2d.h"

/// C 侧的演示用角色/敌人配置。等 B 的 CharacterDatabase 定稿后，这里只做适配。
struct CharacterPreset {
    std::string id;
    std::string name;
    std::string title;
    std::string mechanic;
    std::string portrait;
    int maxHealth = 70;
    std::vector<std::string> deck;
    std::vector<std::string> relics;
    cocos2d::Color4F accent;
};

struct EnemyPreset {
    std::string id;
    std::string portrait;
};

inline const std::vector<CharacterPreset>& characterPresets() {
    static const std::vector<CharacterPreset> presets = {
        {
            "milk_dragon",
            "奶龙",
            "平静与愤怒的行者",
            "在平静中积蓄能量，在愤怒中打出双倍伤害。",
            "art/characters/milk_dragon.png",
            70,
            {"strike", "strike", "strike", "strike", "strike",
             "defend", "defend", "defend", "defend", "defend",
             "calm", "wrath"},
            {"milk_egg"},
            cocos2d::Color4F(0.95f, 0.80f, 0.42f, 1.0f)
        },
        {
            "sukuna",
            "两面宿傩",
            "诅咒之王",
            "以斩击、火焰与领域压制对手，牌组专属宿傩牌。",
            "art/characters/sukuna.png",
            80,
            {"strike", "strike", "strike", "strike", "strike",
             "defend", "defend", "defend", "defend", "defend",
             "kai", "hachi"},
            {"sukuna_finger"},
            cocos2d::Color4F(0.88f, 0.22f, 0.20f, 1.0f)
        }
    };
    return presets;
}

inline const CharacterPreset* findCharacterPreset(const std::string& id) {
    for (const auto& preset : characterPresets()) {
        if (preset.id == id) return &preset;
    }
    return nullptr;
}

inline const std::vector<EnemyPreset>& demoEncounter() {
    static const std::vector<EnemyPreset> enemies = {
        {"biter_first", "art/enemies/centipede.png"},
        {"biter_second", "art/enemies/werewolf.png"}
    };
    return enemies;
}

inline std::vector<EnemyPreset> encounterForBattle(int battleIndex) {
    // 普通战只轮换 B/A 已定义的普通怪物：
    // 小啃兽（成对出现）、故障机器人、史莱姆、潮湿海螺、下水道蚌、普通小怪。
    static const std::vector<std::vector<EnemyPreset>> encounters = {
        {{"biter_first", "art/enemies/centipede.png"},
         {"biter_second", "art/enemies/werewolf.png"}},
        {{"fault_robot", "art/enemies/whale.png"}},
        {{"big_slime", "art/enemies/big_slime.png"}},
        {{"wet_conch", "art/enemies/crab.png"}},
        {{"sewer_clam", "art/enemies/jelly.png"}},
        {{"brute", "art/enemies/diver.png"}}
    };
    // 每次进入房间都重新随机抽取一组，battleIndex 只用于让不同战斗的种子不同。
    std::random_device device;
    std::mt19937 random(device() ^ static_cast<unsigned int>(battleIndex + 1));
    std::uniform_int_distribution<size_t> pick(0, encounters.size() - 1);
    return encounters[pick(random)];
}

inline std::vector<EnemyPreset> eliteEncounterForBattle(int battleIndex) {
    // 精英战只从 B 设计的三个精英中轮换：鬼祟珊瑚群、戒律钟僧、异鸟。
    static const std::vector<std::vector<EnemyPreset>> encounters = {
        {{"eerie_coral", "art/enemies/plant.png"}},
        {{"bell_monk", "art/enemies/cultist.png"}},
        {{"strange_bird", "art/enemies/angler.png"}}
    };
    std::random_device device;
    std::mt19937 random(device() ^ static_cast<unsigned int>(battleIndex + 1));
    std::uniform_int_distribution<size_t> pick(0, encounters.size() - 1);
    return encounters[pick(random)];
}

inline std::string enemyPortrait(const std::string& id) {
    // B/A 的怪物暂无专属立绘，先从现有素材中选择对应图片；没有记录时统一回退到 diver.png。
    static const std::vector<EnemyPreset> portraits = {
        {"brute", "art/enemies/diver.png"},
        {"big_slime", "art/enemies/big_slime.png"},
        {"small_slime", "art/enemies/small_slime.png"},
        {"wet_conch", "art/enemies/crab.png"},
        {"biter_first", "art/enemies/centipede.png"},
        {"biter_second", "art/enemies/werewolf.png"},
        {"sewer_clam", "art/enemies/jelly.png"},
        {"bell_monk", "art/enemies/cultist.png"},
        {"eerie_coral", "art/enemies/plant.png"},
        {"strange_bird", "art/enemies/angler.png"},
        {"fault_robot", "art/enemies/whale.png"},
        {"boss_bear", "art/enemies/boss_bear.png"},
        {"boss_gojo", "art/enemies/boss_gojo.png"},
        {"diver", "art/enemies/diver.png"},
        {"crab", "art/enemies/crab.png"}
    };
    for (const auto& entry : portraits) {
        if (entry.id == id) return entry.portrait;
    }
    return "art/enemies/diver.png";
}
