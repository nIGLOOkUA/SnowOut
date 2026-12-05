#include "Pickup.h"
#include "Assets.h"
#include "Config.h"

Pickup* Pickup::create(PickupType type, Vec2 position)
{
    auto pickup = new Pickup();
    if (pickup->init(type, position))
    {
        pickup->autorelease();
        return pickup;
    }
    delete pickup;
    return nullptr;
}

bool Pickup::init(PickupType type, Vec2 position)
{
    if (!GameObject::init()) return false;

    _type = type;
    setPosition(position);
    const char* path = Assets::ITEM_AXE;
    switch (_type)
    {
    case PickupType::Axe: break;
    case PickupType::Crampons: path = Assets::ITEM_CRAMPONS; break;
    case PickupType::Fuel: path = Assets::ITEM_FUEL; break;
    }

    Sprite* sprite = nullptr;
    if (FileUtils::getInstance()->isFileExist(path)) sprite = Sprite::create(path);
    if (sprite)
    {
        sprite->setScale(Config::ITEM_SCALE);
        _visual = sprite;
    }
    else
    {
        auto marker = DrawNode::create();
        marker->drawSolidCircle(Vec2::ZERO, Config::ITEM_TRIGGER_SIZE / 4, 0, 16, Color4F::YELLOW);
        _visual = marker;
    }
    addChild(_visual);
    _visualScale = _visual->getScale();
    reset();
    return true;
}

void Pickup::reset()
{
    if (_collected && _type != PickupType::Fuel) return;

    _collected = false;
    setVisible(true);
    _visual->stopAllActions();
    _visual->setVisible(true);
    _visual->setScale(_visualScale);
    _visual->setPosition(Vec2::ZERO);
    _visual->runAction(RepeatForever::create(Sequence::create(
        MoveBy::create(Config::ITEM_BOB_TIME, Vec2(0, Config::ITEM_BOB_HEIGHT)),
        MoveBy::create(Config::ITEM_BOB_TIME, Vec2(0, -Config::ITEM_BOB_HEIGHT)), nullptr)));
}

Rect Pickup::getWorldRect() const
{
    const float width = Config::ITEM_TRIGGER_SIZE * getScaleX();
    const float height = Config::ITEM_TRIGGER_SIZE * getScaleY();
    return Rect(getPositionX() - width / 2, getPositionY() - height / 2, width, height);
}

void Pickup::collect(bool animate)
{
    if (_collected) return;
    _collected = true;
    _visual->stopAllActions();
    if (!animate)
    {
        setVisible(false);
        return;
    }
    _visual->runAction(Sequence::create(
        ScaleTo::create(Config::ITEM_COLLECT_TIME, 0.0f), Hide::create(), nullptr));
}