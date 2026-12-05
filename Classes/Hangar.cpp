#include "Hangar.h"
#include "Assets.h"
#include "Config.h"
#include "SoundManager.h"

static Node* hangarVisual(const char* path, const Size& size, const Color4F& color, float bottomPadding = 0.0f)
{
    Sprite* sprite = nullptr;
    if (FileUtils::getInstance()->isFileExist(path)) sprite = Sprite::create(path);
    if (sprite)
    {
        sprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        sprite->setPositionY(-bottomPadding);
        return sprite;
    }
    auto fallback = DrawNode::create();
    fallback->drawSolidRect(Vec2(-size.width / 2, 0), Vec2(size.width / 2, size.height), color);
    return fallback;
}

Hangar* Hangar::create(Vec2 carParkPos, float gateX)
{
    auto hangar = new Hangar();
    if (hangar->init(carParkPos, gateX))
    {
        hangar->autorelease();
        return hangar;
    }
    delete hangar;
    return nullptr;
}

bool Hangar::init(Vec2 carParkPos, float gateX)
{
    if (!GameObject::init()) return false;
    setPosition(carParkPos);

    const Size buildingSize(Config::HANGAR_BUILDING_W, Config::HANGAR_BUILDING_H);
    addChild(hangarVisual(Assets::HANGAR_BUILDING, buildingSize,
                          Color4F(0.24f, 0.31f, 0.37f, 1.0f), Config::HANGAR_BUILDING_BOTTOM_PADDING));

    const Size gateSize(Config::HANGAR_GATE_W, Config::HANGAR_GATE_H);
    _gateStart = Vec2(gateX - carParkPos.x, 0);
    _gate = Node::create();
    _gate->setPosition(_gateStart);
    _gate->setCascadeOpacityEnabled(true);
    _gate->addChild(hangarVisual(Assets::HANGAR_GATE, gateSize,
                                Color4F(0.38f, 0.45f, 0.50f, 1.0f)));

    auto body = PhysicsBody::createBox(gateSize, PhysicsMaterial(1, 0, 0),
                                       Vec2(0, gateSize.height / 2));
    body->setDynamic(false);
    body->setCategoryBitmask(CAT_GROUND);
    body->setCollisionBitmask(CAT_PLAYER);
    _gate->setPhysicsBody(body);
    addChild(_gate, 1);
    return true;
}

bool Hangar::canEnter(const Rect& player) const
{
    const auto pos = getCarParkPos();
    const float distance = Config::INTERACT_DISTANCE;
    const Rect interaction(pos.x - distance, pos.y, 2 * distance, Config::CAR_BODY_H);
    return interaction.intersectsRect(player);
}

void Hangar::updateGate(const Rect& car)
{
    const float gateLeft = getPositionX() + _gateStart.x - Config::HANGAR_GATE_W / 2;
    if (car.getMaxX() >= gateLeft) smashGate();
}

void Hangar::smashGate()
{
    if (_gateBroken) return;
    _gateBroken = true;
    _gate->getPhysicsBody()->setEnabled(false);
    const float time = Config::GATE_SMASH_TIME;
    auto flight = Spawn::create(MoveBy::create(time, Vec2(Config::GATE_SMASH_X, Config::GATE_SMASH_Y)),
                               RotateBy::create(time, Config::GATE_SMASH_ANGLE),
                               FadeOut::create(time), nullptr);
    _gate->runAction(Sequence::create(flight, Hide::create(), nullptr));
    SoundManager::getInstance().playSfx(Assets::SFX_GATE);
}

void Hangar::reset()
{
    if (!_gateBroken) return;
    _gateBroken = false;
    _gate->stopAllActions();
    _gate->setPosition(_gateStart);
    _gate->setRotation(0);
    _gate->setOpacity(255);
    _gate->setVisible(true);
    _gate->getPhysicsBody()->setEnabled(true);
}