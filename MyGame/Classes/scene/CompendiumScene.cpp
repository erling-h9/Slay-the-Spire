#include "scene/CompendiumScene.h"

#include <algorithm>
#include <string>

#include "scene/CharacterPresets.h"
#include "scene/SceneRouter.h"
#include "ui/Art.h"
#include "ui/Theme.h"
#include "ui/UiButton.h"

USING_NS_CC;

namespace {

const int kCardsPerPage = 5;

const std::vector<std::string>& milkCards() {
    static const std::vector<std::string> ids = {
        "calm", "wrath", "milk_egg_card", "milk_combo", "milk_laugh",
        "milk_gloom", "glance", "meditate", "prostration", "crescendo",
        "prayer", "clear_mind", "indignation", "worship", "roundhouse_kick",
        "wallop", "sands_of_time", "blasphemy", "ragnarok", "scrawl",
        "vault", "dragon_form", "devotion", "brilliance", "lesson_learned",
        "tantrum", "milk_descend", "mental_fortress", "reject_with_hand",
        "signature_move", "flame_mark"
    };
    return ids;
}

const std::vector<std::string>& sukunaCards() {
    static const std::vector<std::string> ids = {
        "kai", "hachi", "hachi_spiderweb", "kai_slash", "kai_combo",
        "chant_scale_reversal", "chant_meteor", "ignite", "combust", "ten_dogs",
        "ten_elephant", "reverse_technique", "vow_furnace", "kindle", "ten_nue",
        "shoot_fire", "dust_explosion", "vow_slash", "domain_chimera", "domain_shrine",
        "furnace_open", "mahoraga", "world_slash", "ten_agito", "vow_start"
    };
    return ids;
}

const std::vector<CompendiumScene::CharacterEntry>& entries();

}  // namespace

Scene* CompendiumScene::createScene() {
    return CompendiumScene::create();
}

bool CompendiumScene::init() {
    if (!BaseScene::init()) return false;
    buildBackground();
    _content = Node::create();
    addChild(_content, 10);
    showCharacters();
    return true;
}

void CompendiumScene::buildBackground() {
    if (Sprite* background = Art::cover("art/menu/bg_menu.jpg", _visible)) {
        addChild(background, -90);
    }
    DrawNode* veil = DrawNode::create();
    veil->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(_visible.width, _visible.height),
                        Color4F(0.0f, 0.0f, 0.0f, 0.56f));
    addChild(veil, -80);
}

void CompendiumScene::clearContent() {
    if (_content != nullptr) {
        _content->removeAllChildren();
    }
    _cardsLayer = nullptr;
    _pageLabel = nullptr;
}

void CompendiumScene::showCharacters() {
    clearContent();
    _cards.clear();
    _characterId.clear();

    Label* title = Theme::labelOutline("图 鉴", 46.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 3);
    title->setPosition(P(640.0f, 650.0f));
    _content->addChild(title, 1);

    Label* subtitle = Theme::label("选择角色，查看该角色的专属技能牌", 16.0f, Theme::TEXT_DIM);
    subtitle->setPosition(P(640.0f, 610.0f));
    _content->addChild(subtitle, 1);

    buildCharacterCard(entries()[0], 420.0f, 355.0f);
    buildCharacterCard(entries()[1], 860.0f, 355.0f);

    UiButton* back = UiButton::create("返回主菜单", Size(150.0f, 42.0f), UiButton::Style::Ghost,
                                      []() { SceneRouter::get().gotoMainMenu(); });
    back->setPosition(P(88.0f, 660.0f));
    _content->addChild(back, 5);
}

void CompendiumScene::buildCharacterCard(const CharacterEntry& entry, float x, float y) {
    Node* card = Node::create();
    card->setContentSize(Size(360.0f, 470.0f));
    card->setPosition(P(x, y));
    _content->addChild(card, 2);

    Node* panel = Theme::panel(Size(360.0f, 470.0f), 18.0f,
                               Color4F(0.045f, 0.05f, 0.065f, 0.95f),
                               Theme::withAlpha(Theme::GOLD, 0.38f), 2.0f);
    card->addChild(panel, 0);

    if (Sprite* portrait = Art::sprite(entry.portrait)) {
        const Size size = portrait->getContentSize();
        const float scale = (std::min)(300.0f / size.width, 290.0f / size.height);
        portrait->setScale(scale);
        portrait->setPosition(Vec2(0.0f, 65.0f));
        card->addChild(portrait, 1);
    }

    Label* name = Theme::label(entry.name, 30.0f, Theme::GOLD_LIGHT);
    name->setPosition(Vec2(0.0f, -120.0f));
    card->addChild(name, 2);

    Label* count = Theme::label(std::to_string(entry.cardCount) + " 张专属牌", 16.0f, Theme::TEXT_DIM);
    count->setPosition(Vec2(0.0f, -162.0f));
    card->addChild(count, 2);

    Label* hint = Theme::label("点击查看", 14.0f, Theme::withAlpha(Theme::TEXT_MAIN, 0.75f));
    hint->setPosition(Vec2(0.0f, -198.0f));
    card->addChild(hint, 2);

    const std::string characterId = entry.id;
    auto listener = EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);

    auto hit = [card](Touch* touch) {
        const Vec2 local = card->convertToNodeSpace(touch->getLocation());
        return Rect(-180.0f, -235.0f, 360.0f, 470.0f).containsPoint(local);
    };
    listener->onTouchBegan = [hit](Touch* touch, Event*) { return hit(touch); };
    listener->onTouchEnded = [this, characterId](Touch* touch, Event*) {
        (void)touch;
        showCards(characterId);
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(listener, card);
}

void CompendiumScene::showCards(const std::string& characterId) {
    clearContent();
    _characterId = characterId;
    _cards = (characterId == "sukuna") ? sukunaCards() : milkCards();
    _page = 0;

    const CharacterPreset* preset = findCharacterPreset(characterId);
    const std::string name = preset != nullptr ? preset->name : characterId;

    Label* title = Theme::labelOutline("图鉴 · " + name, 36.0f, Theme::GOLD,
                                       Color4F(0.0f, 0.0f, 0.0f, 0.9f), 2);
    title->setPosition(P(640.0f, 650.0f));
    _content->addChild(title, 1);

    Label* subtitle = Theme::label("专属牌 " + std::to_string(_cards.size()) + " 张（不含通用打击/防御）",
                                   14.0f, Theme::TEXT_DIM);
    subtitle->setPosition(P(640.0f, 612.0f));
    _content->addChild(subtitle, 1);

    UiButton* backMain = UiButton::create("返回主菜单", Size(150.0f, 42.0f), UiButton::Style::Ghost,
                                          []() { SceneRouter::get().gotoMainMenu(); });
    backMain->setPosition(P(88.0f, 660.0f));
    _content->addChild(backMain, 5);

    UiButton* backCharacters = UiButton::create("换角色", Size(150.0f, 42.0f), UiButton::Style::Ghost,
                                                [this]() { showCharacters(); });
    backCharacters->setPosition(P(640.0f, 72.0f));
    _content->addChild(backCharacters, 5);

    _cardsLayer = Node::create();
    _content->addChild(_cardsLayer, 2);

    UiButton* prev = UiButton::create("上一页", Size(140.0f, 40.0f), UiButton::Style::Ghost,
                                      [this]() { changePage(-1); });
    prev->setPosition(P(440.0f, 140.0f));
    _content->addChild(prev, 5);

    UiButton* next = UiButton::create("下一页", Size(140.0f, 40.0f), UiButton::Style::Ghost,
                                      [this]() { changePage(1); });
    next->setPosition(P(840.0f, 140.0f));
    _content->addChild(next, 5);

    _pageLabel = Theme::label("", 14.0f, Theme::TEXT_MAIN);
    _pageLabel->setPosition(P(640.0f, 140.0f));
    _content->addChild(_pageLabel, 2);

    refreshCards();
}

void CompendiumScene::refreshCards() {
    if (_cardsLayer == nullptr) return;
    _cardsLayer->removeAllChildren();

    const int total = static_cast<int>(_cards.size());
    const int pages = (std::max)(1, (total + kCardsPerPage - 1) / kCardsPerPage);
    _page = (std::max)(0, (std::min)(_page, pages - 1));

    if (_pageLabel != nullptr) {
        _pageLabel->setString("第 " + std::to_string(_page + 1) + " / " +
                              std::to_string(pages) + " 页");
    }

    const int begin = _page * kCardsPerPage;
    const int end = (std::min)(total, begin + kCardsPerPage);
    const int visible = end - begin;
    for (int k = 0; k < visible; ++k) {
        const std::string& cardId = _cards[begin + k];
        if (Sprite* card = Art::sprite("art/cards/full/" + cardId + ".png")) {
            card->setScale(0.58f);
            card->setPosition(P(640.0f + (k - (visible - 1) * 0.5f) * 176.0f, 365.0f));
            _cardsLayer->addChild(card, 1);
        } else {
            Label* missing = Theme::label(cardId + "（缺少卡面）", 14.0f, Theme::TEXT_DIM);
            missing->setPosition(P(640.0f + (k - (visible - 1) * 0.5f) * 176.0f, 365.0f));
            _cardsLayer->addChild(missing, 1);
        }
    }
}

void CompendiumScene::changePage(int delta) {
    const int total = static_cast<int>(_cards.size());
    const int pages = (std::max)(1, (total + kCardsPerPage - 1) / kCardsPerPage);
    const int next = (std::max)(0, (std::min)(_page + delta, pages - 1));
    if (next != _page) {
        _page = next;
        refreshCards();
    }
}

namespace {

const std::vector<CompendiumScene::CharacterEntry>& entries() {
    static const std::vector<CompendiumScene::CharacterEntry> list = {
        {"milk_dragon", "奶龙", "art/characters/milk_dragon.png", 31},
        {"sukuna", "两面宿傩", "art/characters/sukuna.png", 25}
    };
    return list;
}

}  // namespace
