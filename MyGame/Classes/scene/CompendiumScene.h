#pragma once

#include <string>
#include <vector>

#include "scene/BaseScene.h"

/**
 * 图鉴：先选择角色，再分页查看该角色的专属牌卡面。
 * 图鉴不依赖当前冒险进度，主菜单可直接进入。
 */
class CompendiumScene : public BaseScene {
public:
    CREATE_FUNC(CompendiumScene);

    static cocos2d::Scene* createScene();
    bool init() override;

    struct CharacterEntry {
        std::string id;
        std::string name;
        std::string portrait;
        int cardCount = 0;
    };

private:

    void buildBackground();
    void clearContent();
    void showCharacters();
    void showCards(const std::string& characterId);
    void buildCharacterCard(const CharacterEntry& entry, float x, float y);
    void refreshCards();
    void changePage(int delta);

    cocos2d::Node* _content = nullptr;
    cocos2d::Node* _cardsLayer = nullptr;
    cocos2d::Label* _pageLabel = nullptr;
    std::string _characterId;
    std::vector<std::string> _cards;
    int _page = 0;
};
