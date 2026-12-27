#include "scene/MapViewData.h"

#include <utility>

#include "ui/Theme.h"

USING_NS_CC;

const MapNodeData* MapViewData::find(int id) const {
    for (const MapNodeData& node : nodes) {
        if (node.id == id) {
            return &node;
        }
    }
    return nullptr;
}

MapViewData MapViewData::demoChapter1() {
    MapViewData data;
    data.chapterTitle = "第一章 · 高塔底层";
    data.chapterSubtitle = "滚轮上下查看地图；选择路线，沿金色虚线攀向首领";
    data.startPos = Vec2(640.0f, 80.0f);
    data.startNext = {0, 1};

    auto add = [&data](int id, MapNodeType type, float x, float y, std::vector<int> next) {
        MapNodeData node;
        node.id = id;
        node.type = type;
        node.pos = Vec2(x, y);
        node.next = std::move(next);
        data.nodes.push_back(node);
    };

    // 多线路并行地图：共 16 个节点，7 层分支后汇合到火焰与首领。
    // 层宽 2 / 3 / 2 / 2 / 3 / 2 / 1，节点错位摆放，避免排成整齐的两列。
    // 普通怪 / 精英 / 宝箱 / 火焰穿插出现，避免特殊节点扎堆。
    // 第 1 层：两条普通战斗路线
    add(0, MapNodeType::Battle, 470.0f, 150.0f, {2, 3});
    add(1, MapNodeType::Battle, 760.0f, 185.0f, {3, 4});

    // 第 2 层：战斗 / 宝箱 / 战斗
    add(2, MapNodeType::Battle, 390.0f, 300.0f, {5, 6});
    add(3, MapNodeType::Treasure, 610.0f, 335.0f, {5, 6});
    add(4, MapNodeType::Battle, 850.0f, 280.0f, {5, 6});

    // 第 3 层：火焰 / 战斗
    add(5, MapNodeType::Rest, 470.0f, 470.0f, {7, 8});
    add(6, MapNodeType::Battle, 760.0f, 450.0f, {7, 8});

    // 第 4 层：精英 / 宝箱
    add(7, MapNodeType::Elite, 360.0f, 610.0f, {9, 10, 11});
    add(8, MapNodeType::Treasure, 620.0f, 590.0f, {9, 10, 11});

    // 第 5 层：战斗 / 火焰 / 战斗
    add(9, MapNodeType::Battle, 470.0f, 730.0f, {12, 13});
    add(10, MapNodeType::Rest, 670.0f, 760.0f, {12, 13});
    add(11, MapNodeType::Battle, 870.0f, 720.0f, {12, 13});

    // 第 6 层：精英 / 宝箱
    add(12, MapNodeType::Elite, 420.0f, 890.0f, {14});
    add(13, MapNodeType::Treasure, 700.0f, 870.0f, {14});

    // 第 7 层：火焰，之后进入最终首领
    add(14, MapNodeType::Rest, 580.0f, 1020.0f, {15});

    // 最终首领
    add(15, MapNodeType::Boss, 650.0f, 1170.0f, {});

    return data;
}

const char* mapNodeName(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return "战斗";
        case MapNodeType::Elite:
            return "精英";
        case MapNodeType::Rest:
            return "休息";
        case MapNodeType::Treasure:
            return "宝箱";
        case MapNodeType::Boss:
            return "首领";
    }
    return "未知";
}

const char* mapNodeIcon(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return "战";
        case MapNodeType::Elite:
            return "精";
        case MapNodeType::Rest:
            return "休";
        case MapNodeType::Treasure:
            return "宝";
        case MapNodeType::Boss:
            return "王";
    }
    return "?";
}

const char* mapNodeDescription(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return "普通战斗：击败敌人后三选一获得卡牌";
        case MapNodeType::Elite:
            return "精英战斗：更强的敌人，胜利后额外获得遗物";
        case MapNodeType::Rest:
            return "休息处：回复生命，或整理牌组";
        case MapNodeType::Treasure:
            return "宝箱：获得遗物或金币";
        case MapNodeType::Boss:
            return "首领：本章最终敌人，击败后通关本章";
    }
    return "";
}

Color4F mapNodeColor(MapNodeType type) {
    switch (type) {
        case MapNodeType::Battle:
            return Color4F(0.710f, 0.337f, 0.251f, 1.0f);
        case MapNodeType::Elite:
            return Color4F(0.620f, 0.290f, 0.360f, 1.0f);
        case MapNodeType::Rest:
            return Color4F(0.350f, 0.550f, 0.380f, 1.0f);
        case MapNodeType::Treasure:
            return Color4F(0.720f, 0.560f, 0.270f, 1.0f);
        case MapNodeType::Boss:
            return Color4F(0.550f, 0.220f, 0.220f, 1.0f);
    }
    return Theme::TEXT_DIM;
}
