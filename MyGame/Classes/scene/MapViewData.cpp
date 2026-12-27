#include "scene/MapViewData.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <utility>
#include <vector>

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
    data.chapterSubtitle = "16 层多路线地图；滚轮上下查看，选择路线攀向首领";
    data.startPos = Vec2(640.0f, 80.0f);
    data.routeLength = 16;

    // 固定随机种子：每次回到地图时同一套路线不会变化，但节点位置和特殊牌类型不规则。
    std::mt19937 rng(20261227u);
    const int kBranchLayers = 15;
    // 前 15 层每层 2~4 个节点，最后一层是首领；任何路线都要走满 16 个节点。
    const int kCounts[kBranchLayers] = {3, 2, 4, 3, 2, 3, 4, 2, 3, 4, 3, 2, 3, 4, 2};

    // 每 5 层为一组：每组随机挑两个非精英层放宝箱和火焰，其余为普通战斗。
    // 精英层按 3~5 层间隔随机抽取，整层标注，保证每条路线都会遇到精英。
    std::vector<MapNodeType> special(kBranchLayers, MapNodeType::Battle);
    static const int kElitePatterns[][3] = {
        {3, 7, 11},
        {3, 7, 12},
        {3, 8, 12},
        {4, 8, 12},
        {4, 9, 12}
    };
    const auto& elitePattern = kElitePatterns[rng() % 5];
    for (int layer : elitePattern) {
        special[layer] = MapNodeType::Elite;
    }

    for (int base = 0; base < kBranchLayers; base += 5) {
        std::vector<int> candidates;
        for (int layer = base; layer < base + 5 && layer < kBranchLayers; ++layer) {
            if (special[layer] == MapNodeType::Battle) candidates.push_back(layer);
        }
        std::shuffle(candidates.begin(), candidates.end(), rng);
        if (candidates.size() >= 2) {
            special[candidates[0]] = MapNodeType::Treasure;
            special[candidates[1]] = MapNodeType::Rest;
        }
    }

    static const float kLanes2[2] = {360.0f, 920.0f};
    static const float kLanes3[3] = {220.0f, 640.0f, 1060.0f};
    static const float kLanes4[4] = {190.0f, 510.0f, 790.0f, 1090.0f};
    std::vector<std::vector<int>> layerIds(kBranchLayers);

    for (int layer = 0; layer < kBranchLayers; ++layer) {
        const int count = kCounts[layer];
        std::vector<float> lanes;
        if (count == 2) lanes.assign(kLanes2, kLanes2 + 2);
        else if (count == 3) lanes.assign(kLanes3, kLanes3 + 3);
        else lanes.assign(kLanes4, kLanes4 + 4);
        std::shuffle(lanes.begin(), lanes.end(), rng);

        for (int k = 0; k < count; ++k) {
            MapNodeData node;
            node.id = static_cast<int>(data.nodes.size());
            node.type = MapNodeType::Battle;
            // 每层横向、纵向都错开一点，避免整齐的网格感。
            float x = lanes[k] + static_cast<float>(static_cast<int>(rng() % 41) - 20);
            float y = 160.0f + layer * 130.0f +
                      static_cast<float>(static_cast<int>(rng() % 25) - 12);
            x = (std::max)(130.0f, (std::min)(1150.0f, x));
            node.pos = Vec2(x, y);
            data.nodes.push_back(node);
            layerIds[layer].push_back(node.id);
        }

        if (special[layer] == MapNodeType::Elite) {
            // 整层精英：不管走哪条路，都会在 3~5 个节点内遇到精英。
            for (int id : layerIds[layer]) {
                data.nodes[id].type = MapNodeType::Elite;
            }
        } else if (special[layer] != MapNodeType::Battle) {
            const int pick = static_cast<int>(rng() % count);
            const int id = layerIds[layer][pick];
            data.nodes[id].type = special[layer];
        }
    }

    MapNodeData boss;
    boss.id = static_cast<int>(data.nodes.size());
    boss.type = MapNodeType::Boss;
    boss.pos = Vec2(640.0f, 160.0f + 15.0f * 130.0f);
    data.nodes.push_back(boss);
    const int bossId = boss.id;

    data.startNext = layerIds[0];

    auto addEdge = [&data](int from, int to) {
        std::vector<int>& next = data.nodes[from].next;
        if (std::find(next.begin(), next.end(), to) == next.end()) {
            next.push_back(to);
        }
    };

    // 每层节点连向下一层最近的 2 个节点，并保证下一层每个节点都有入口。
    for (int layer = 0; layer < kBranchLayers - 1; ++layer) {
        const std::vector<int>& prevIds = layerIds[layer];
        const std::vector<int>& nextIds = layerIds[layer + 1];

        for (int prevId : prevIds) {
            std::vector<int> order = nextIds;
            const float px = data.nodes[prevId].pos.x;
            std::sort(order.begin(), order.end(), [&data, px](int a, int b) {
                const float da = std::fabs(data.nodes[a].pos.x - px);
                const float db = std::fabs(data.nodes[b].pos.x - px);
                return da < db;
            });
            const int take = (std::min)(2, static_cast<int>(order.size()));
            for (int k = 0; k < take; ++k) {
                addEdge(prevId, order[k]);
            }
        }

        for (int nextId : nextIds) {
            bool hasIncoming = false;
            for (int prevId : prevIds) {
                const std::vector<int>& next = data.nodes[prevId].next;
                if (std::find(next.begin(), next.end(), nextId) != next.end()) {
                    hasIncoming = true;
                    break;
                }
            }
            if (!hasIncoming && !prevIds.empty()) {
                int nearest = prevIds[0];
                for (int prevId : prevIds) {
                    const float d = std::fabs(data.nodes[prevId].pos.x -
                                              data.nodes[nextId].pos.x);
                    const float best = std::fabs(data.nodes[nearest].pos.x -
                                                 data.nodes[nextId].pos.x);
                    if (d < best) nearest = prevId;
                }
                addEdge(nearest, nextId);
            }
        }
    }

    for (int id : layerIds[kBranchLayers - 1]) {
        addEdge(id, bossId);
    }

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
