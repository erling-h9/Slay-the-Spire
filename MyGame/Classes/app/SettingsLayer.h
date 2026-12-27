#pragma once
#include "cocos2d.h"

class SettingsLayer : public cocos2d::LayerColor {
public:
    CREATE_FUNC(SettingsLayer);
    static void open();
    static void playClick();
    bool init() override;
private:
    void updateLabels();
    cocos2d::Label* mode_ = nullptr;
};
