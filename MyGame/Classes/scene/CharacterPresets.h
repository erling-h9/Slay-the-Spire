#pragma once

#include <string>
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
        {"brute", "art/enemies/diver.png"},
        {"wet_conch", "art/enemies/crab.png"},
        {"big_slime", "art/enemies/big_slime.png"},
        {"small_slime", "art/enemies/small_slime.png"},
        {"biter_first", "art/enemies/centipede.png"},
        {"biter_second", "art/enemies/werewolf.png"},
        {"strange_bird", "art/enemies/angler.png"},
        {"sewer_clam", "art/enemies/jelly.png"},
        {"bell_monk", "art/enemies/cultist.png"},
        {"eerie_coral", "art/enemies/plant.png"},
        {"fault_robot", "art/enemies/whale.png"}
    };
    return enemies;
}

inline const std::vector<EnemyPreset>& encounterForBattle(int battleIndex) {
    // 普通战使用队友定义的普通敌人；小啃兽按 B 的文档成对出场，大史莱姆会分裂成小史莱姆。
    static const std::vector<std::vector<EnemyPreset>> encounters = {
        {{"biter_first", "art/enemies/centipede.png"},
         {"biter_second", "art/enemies/werewolf.png"}},
        {{"brute", "art/enemies/diver.png"}},
        {{"wet_conch", "art/enemies/crab.png"}},
        {{"big_slime", "art/enemies/big_slime.png"}},
        {{"sewer_clam", "art/enemies/jelly.png"}},
        {{"fault_robot", "art/enemies/whale.png"}}
    };
    const size_t index = static_cast<size_t>((battleIndex < 0 ? 0 : battleIndex) % encounters.size());
    return encounters[index];
}

inline const std::vector<EnemyPreset>& eliteEncounterForBattle(int battleIndex) {
    // 精英战使用队友定义的精英敌人，形象只沿用素材库，不改变敌人机制。
    static const std::vector<std::vector<EnemyPreset>> encounters = {
        {{"strange_bird", "art/enemies/angler.png"}},
        {{"bell_monk", "art/enemies/cultist.png"}},
        {{"eerie_coral", "art/enemies/plant.png"}}
    };
    const size_t index = static_cast<size_t>((battleIndex < 0 ? 0 : battleIndex) % encounters.size());
    return encounters[index];
}

inline std::string enemyPortrait(const std::string& id) {
    static const std::vector<EnemyPreset> portraits = {
        {"brute", "art/enemies/diver.png"},
        {"big_slime", "art/enemies/big_slime.png"},
        {"small_slime", "art/enemies/small_slime.png"},
        {"wet_conch", "art/enemies/crab.png"},
        {"biter_first", "art/enemies/centipede.png"},
        {"biter_second", "art/enemies/werewolf.png"},
        {"strange_bird", "art/enemies/angler.png"},
        {"sewer_clam", "art/enemies/jelly.png"},
        {"bell_monk", "art/enemies/cultist.png"},
        {"eerie_coral", "art/enemies/plant.png"},
        {"fault_robot", "art/enemies/whale.png"},
        {"centipede", "art/enemies/centipede.png"},
        {"werewolf", "art/enemies/werewolf.png"},
        {"diver", "art/enemies/diver.png"},
        {"squid", "art/enemies/squid.png"},
        {"boss_bear", "art/enemies/boss_bear.png"},
        {"boss_gojo", "art/enemies/boss_gojo.png"},
        {"whale", "art/enemies/whale.png"},
        {"angler", "art/enemies/angler.png"},
        {"cultist", "art/enemies/cultist.png"},
        {"jelly", "art/enemies/jelly.png"},
        {"plant", "art/enemies/plant.png"},
        {"crab", "art/enemies/crab.png"}
    };
    for (const auto& entry : portraits) {
        if (entry.id == id) return entry.portrait;
    }
    return "art/enemies/diver.png";
}
