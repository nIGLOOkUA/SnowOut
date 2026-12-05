#include "Car.h"
#include "Assets.h"
#include "Config.h"
#include "SoundManager.h"
#include <algorithm>
#include <cmath>
USING_NS_CC;

static Sprite* loadCarSprite(const char* path)
{
    auto files = FileUtils::getInstance();
    const bool notify = files->isPopupNotify();
    files->setPopupNotify(false);
    const bool exists = files->isFileExist(path);
    files->setPopupNotify(notify);
    if (exists)
    {
        if (auto sprite = Sprite::create(path)) return sprite;
    }

    return nullptr;
}

bool Car::init()
{
    if (!Node::init()) return false;

    setCascadeColorEnabled(true);
    addHeadlight();
    _wheels[0] = addWheel(Config::CAR_REAR_WHEEL_X);
    _wheels[1] = addWheel(Config::CAR_FRONT_WHEEL_X);
    addBody();
    return true;
}

void Car::addBody()
{
    if (auto body = loadCarSprite(Assets::CAR_BODY))
    {
        body->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        body->setScale(Config::CAR_SCALE);
        addChild(body);
        return;
    }

    auto body = DrawNode::create();
    const float halfWidth = Config::CAR_BODY_W / 2;
    body->drawSolidRect(Vec2(-halfWidth, Config::CAR_WHEEL_RADIUS),
                        Vec2(halfWidth, Config::CAR_BODY_H), Color4F(0.18f, 0.28f, 0.35f, 1.0f));
    addChild(body);
}

Node* Car::addWheel(float x)
{
    const float radius = Config::CAR_WHEEL_RADIUS;
    auto wheel = loadCarSprite(Assets::CAR_WHEEL);
    if (wheel)
    {
        wheel->setScale(Config::WHEEL_SCALE);
        wheel->setPosition(x, radius);
        addChild(wheel, -1);
        return wheel;
    }

    auto wheelFallback = DrawNode::create();
    wheelFallback->drawSolidCircle(Vec2::ZERO, radius, 0.0f, 24, Color4F(0.13f, 0.16f, 0.19f, 1.0f));
    wheelFallback->drawLine(Vec2::ZERO, Vec2(radius, 0), Color4F::WHITE);
    wheelFallback->setPosition(x, radius);
    addChild(wheelFallback, -1);
    return wheelFallback;
}

void Car::addHeadlight()
{
    const Vec2 origin(Config::CAR_HEADLIGHT_X, Config::CAR_HEADLIGHT_Y);
    if (auto headlight = loadCarSprite(Assets::CAR_HEADLIGHT))
    {
        headlight->setBlendFunc(BlendFunc::ADDITIVE);
        headlight->setOpacity(Config::CAR_HEADLIGHT_OPACITY);
        headlight->setAnchorPoint(Vec2::ANCHOR_MIDDLE_LEFT);
        headlight->setScale(Config::CAR_SCALE);
        headlight->setPosition(origin);
        addChild(headlight, -2);
        return;
    }

    auto cone = DrawNode::create();
    const float halfHeight = Config::CAR_HEADLIGHT_H / 2;
    const float opacity = Config::CAR_HEADLIGHT_OPACITY / 255.0f;
    cone->setBlendFunc(BlendFunc::ADDITIVE);
    cone->drawTriangle(Vec2::ZERO, Vec2(Config::CAR_HEADLIGHT_W, -halfHeight),
                       Vec2(Config::CAR_HEADLIGHT_W, halfHeight), Color4F(0.62f, 0.82f, 1.0f, opacity));
    cone->setPosition(origin);
    addChild(cone, -2);
}

void Car::placeAt(Vec2 position, int lane)
{
    stopAllActions();
    setColor(Color3B::WHITE);
    setRotation(0);
    _state = CarState::Parked;
    _speed = 0.0f;
    _lane = lane;
    _targetLane = lane;
    setPosition(position);
    for (auto wheel : _wheels) wheel->setRotation(0.0f);
}

void Car::startDriving(float speed, CarState state)
{
    _state = state;
    _speed = speed;
}

void Car::stop()
{
    _state = CarState::Stopped;
    _speed = 0.0f;
}

void Car::update(float dt)
{
    if (_state != CarState::Driving && _state != CarState::Cutscene) return;

    const float distance = _speed * dt;
    setPositionX(getPositionX() + distance);
    const float angle = CC_RADIANS_TO_DEGREES(distance / Config::CAR_WHEEL_RADIUS);
    for (auto wheel : _wheels)
        wheel->setRotation(std::fmod(wheel->getRotation() + angle, 360.0f));

    if (_targetLane == _lane) return;
    _laneTime = std::min(_laneTime + dt, Config::LANE_SWITCH_TIME);
    setPositionY(_laneStartY + (_laneTargetY - _laneStartY) * (_laneTime / Config::LANE_SWITCH_TIME));
    if (_laneTime == Config::LANE_SWITCH_TIME) _lane = _targetLane;
}

bool Car::switchLane(int dir, float laneY0, float laneY1)
{
    const int lane = _lane + dir;
    if (_state != CarState::Driving || _targetLane != _lane || lane < 0 || lane > 1) return false;

    _targetLane = lane;
    _laneStartY = getPositionY();
    if (lane == 0) _laneTargetY = laneY0;
    else _laneTargetY = laneY1;
    _laneTime = 0.0f;
    SoundManager::getInstance().playSfx(Assets::SFX_LANE);
    return true;
}

void Car::crash()
{
    _state = CarState::Crashed;
    _speed = 0.0f;
    setColor(Color3B::RED);
    const float time = Config::CAR_CRASH_SHAKE_TIME;
    const float angle = Config::CAR_CRASH_SHAKE_ANGLE;
    runAction(Sequence::create(RotateTo::create(time, angle),
                               RotateTo::create(time, -angle),
                               RotateTo::create(time, 0), nullptr));
    SoundManager::getInstance().playSfx(Assets::SFX_CAR_CRASH);
}

Rect Car::getHitRect() const
{
    return Rect(getPositionX() - Config::CAR_BODY_W / 2, getPositionY(),
                Config::CAR_BODY_W, Config::CAR_BODY_H);
}

int Car::getLane() const
{
    return _lane;
}