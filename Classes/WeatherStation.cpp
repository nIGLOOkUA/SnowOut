#include "WeatherStation.h"
#include "Assets.h"
#include "Config.h"
#include "Car.h"

WeatherStation* WeatherStation::create(Vec2 position)
{
    auto station = new WeatherStation();
    if (station->init(position))
    {
        station->autorelease();
        return station;
    }
    delete station;
    return nullptr;
}

bool WeatherStation::init(Vec2 position)
{
    if (!GameObject::init()) return false;
    setPosition(position);
    _stopX = position.x - Config::STATION_EXIT_OFFSET_X;
    _playerExitPos = Vec2(Config::CAR_BODY_W / 2 + Config::PLAYER_BODY_W, 0);

    Sprite* stationSprite = nullptr;
    if (FileUtils::getInstance()->isFileExist(Assets::WEATHER_STATION)) stationSprite = Sprite::create(Assets::WEATHER_STATION);
    if (stationSprite)
    {
        stationSprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        addChild(stationSprite);
    }
    else
    {
        auto building = DrawNode::create();
        const float halfWidth = Config::STATION_W / 2;
        building->drawSolidRect(Vec2(-halfWidth, 0), Vec2(halfWidth, Config::STATION_H),
                                Color4F(0.35f, 0.44f, 0.52f, 1.0f));
        addChild(building);
    }

    const auto idle = Assets::playerFrame(Assets::PLAYER_SET_FULL, "idle");
    Sprite* survivorSprite = nullptr;
    if (FileUtils::getInstance()->isFileExist(idle)) survivorSprite = Sprite::create(idle);
    if (survivorSprite)
    {
        survivorSprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        survivorSprite->setScale(Config::PLAYER_SCALE);
        _survivor = survivorSprite;
    }
    else
    {
        auto marker = DrawNode::create();
        const float halfWidth = Config::PLAYER_BODY_W / 2;
        marker->drawSolidRect(Vec2(-halfWidth, 0), Vec2(halfWidth, Config::PLAYER_BODY_H), Color4F::WHITE);
        _survivor = marker;
    }
    _survivor->setVisible(false);
    addChild(_survivor);
    return true;
}

bool WeatherStation::finish(Car* car)
{
    if (car->getState() != CarState::Driving || car->getPositionX() < _stopX) return false;

    car->setPositionX(_stopX);
    car->stop();
    _survivor->setPosition(car->getPosition() - getPosition() + _playerExitPos);
    _survivor->setVisible(true);
    return true;
}

void WeatherStation::reset()
{
    _survivor->setVisible(false);
}