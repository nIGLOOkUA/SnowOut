#include "VictoryScene.h"
#include "Assets.h"
#include "Config.h"
#include "MainMenuScene.h"
#include "SoundManager.h"
#include "Strings.h"
#include "ui/CocosGUI.h"
USING_NS_CC;

bool VictoryScene::init()
{
    if (!Scene::init()) return false;

    addChild(LayerColor::create(Color4B(19, 36, 56, 255), Config::DESIGN_W, Config::DESIGN_H));
    const Vec2 center(Config::DESIGN_W / 2, Config::DESIGN_H / 2);
    for (const char* path : { Assets::BG_SKY[3], Assets::BG_MOUNTAINS[3] })
    {
        if (!FileUtils::getInstance()->isFileExist(path)) continue;
        if (auto background = Sprite::create(path))
        {
            background->setPosition(center);
            addChild(background);
        }
    }
    Sprite* station = nullptr;
    if (FileUtils::getInstance()->isFileExist(Assets::WEATHER_STATION)) station = Sprite::create(Assets::WEATHER_STATION);
    if (station)
    {
        station->setPosition(center);
        addChild(station);
    }

    auto title = Label::createWithTTF(Str::VICTORY, Assets::FONT, Config::VICTORY_TITLE_FONT);
    title->setPosition(center + Vec2(0, Config::DESIGN_H / 3));
    addChild(title);

    const auto buttonPos = center - Vec2(0, Config::DESIGN_H / 3);
    const Size buttonSize(Config::VICTORY_BUTTON_W, Config::VICTORY_BUTTON_H);
    auto panel = LayerColor::create(Color4B(44, 71, 99, 255), buttonSize.width, buttonSize.height);
    panel->setPosition(buttonPos - Vec2(buttonSize.width / 2, buttonSize.height / 2));
    addChild(panel);
    auto button = ui::Button::create();
    button->ignoreContentAdaptWithSize(false);
    button->setContentSize(buttonSize);
    button->setTitleFontName(Assets::FONT);
    button->setTitleFontSize(Config::VICTORY_BUTTON_FONT);
    button->setTitleText(Str::TO_MAIN_MENU);
    button->setPosition(buttonPos);
    button->addClickEventListener([](Ref*) {
        SoundManager::getInstance().playSfx(Assets::SFX_BUTTON);
        Director::getInstance()->replaceScene(MainMenuScene::createScene());
    });
    addChild(button);
    return true;
}