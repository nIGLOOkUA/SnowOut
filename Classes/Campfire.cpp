#include "Campfire.h"
#include "Assets.h"
#include "Config.h"

Campfire* Campfire::create(Vec2 position, int index)
{
    auto campfire = new Campfire();
    if (campfire->init(position, index))
    {
        campfire->autorelease();
        return campfire;
    }
    delete campfire;
    return nullptr;
}

bool Campfire::init(Vec2 position, int index)
{
    if (!GameObject::init()) return false;

    _index = index;
    setPosition(position);
    auto files = FileUtils::getInstance();
    const bool notify = files->isPopupNotify();
    files->setPopupNotify(false);
    const auto path = files->fullPathForFilename(Assets::CAMPFIRE);
    files->setPopupNotify(notify);
    Sprite* sprite = nullptr;
    if (!path.empty()) sprite = Sprite::create(path);
    if (sprite)
    {
        sprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        sprite->setPositionY(-Config::CAMPFIRE_SPRITE_BOTTOM_PADDING * Config::CAMPFIRE_SCALE - Config::DECOR_SINK);
        _visual = sprite;
    }
    else
    {
        auto flame = DrawNode::create();
        const float halfWidth = Config::CAMPFIRE_TRIGGER_W / 2;
        flame->drawTriangle(Vec2(-halfWidth, 0), Vec2(halfWidth, 0),
                            Vec2(0, Config::CAMPFIRE_TRIGGER_H), Color4F::ORANGE);
        _visual = flame;
    }
    _visual->setScale(Config::CAMPFIRE_SCALE);
    addChild(_visual);
    return true;
}

Rect Campfire::getWorldRect() const
{
    const auto position = getPosition();
    return Rect(position.x - Config::CAMPFIRE_TRIGGER_W / 2, position.y, Config::CAMPFIRE_TRIGGER_W, Config::CAMPFIRE_TRIGGER_H);
}

void Campfire::activate()
{
    if (_activated) return;

    _activated = true;
    _visual->runAction(RepeatForever::create(Sequence::create(
        ScaleTo::create(Config::CAMPFIRE_FLICKER_TIME, Config::CAMPFIRE_SCALE * Config::CAMPFIRE_FLICKER_SCALE),
        ScaleTo::create(Config::CAMPFIRE_FLICKER_TIME, Config::CAMPFIRE_SCALE), nullptr)));
}