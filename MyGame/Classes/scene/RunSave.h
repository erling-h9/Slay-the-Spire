#pragma once

#include <string>

struct RunProgress;

/// 单机冒险存档：读写当前冒险进度（角色、血量、牌组、遗物、地图节点）。
class RunSave {
public:
    static bool save(const RunProgress& progress);
    static bool load(RunProgress& progress);
    static bool exists();
    static void clear();
    static std::string path();
};
