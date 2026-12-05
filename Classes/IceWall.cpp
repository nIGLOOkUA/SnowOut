#include "IceWall.h"
#include "Assets.h"
#include "Config.h"
#include "SoundManager.h"

IceWall* IceWall::createBreakable(Vec2 bottomCenter)
{
    return createWall(bottomCenter, 1, 0);
}

IceWall* IceWall::createClimbable(Vec2 bottomCenter, int segments, int exitDir)
{
    if (segments < 1 || (exitDir != -1 && exitDir != 1)) return nullptr;
    return createWall(bottomCenter, segments, exitDir);
}

IceWall* IceWall::createWall(Vec2 bottomCenter, int segments, int exitDir)
{
    auto wall = new IceWall();
    if (wall->initWall(bottomCenter, segments, exitDir))
    {
        wall->autorelease();
        return wall;
    }
    delete wall;
    return nullptr;
}

bool IceWall::initWall(Vec2 bottomCenter, int segments, int exitDir)
{
    if (!GameObject::init()) return false;

    setPosition(bottomCenter);
    _segments = segments;
    _exitDir = exitDir;
    _visual = addSegment(0.0f);
    for (int i = 1; i < _segments; ++i)
        addSegment(i * Config::ICE_WALL_HEIGHT);

    if (!isClimbable())
    {
        const Size size(Config::ICE_WALL_WIDTH, Config::ICE_WALL_HEIGHT);
        auto body = PhysicsBody::createBox(size, PhysicsMaterial(1, 0, 0), Vec2(0, size.height / 2));
        body->setDynamic(false);
        body->setCategoryBitmask(CAT_WALL);
        body->setCollisionBitmask(CAT_PLAYER);
        setPhysicsBody(body);
    }
    return true;
}

Node* IceWall::addSegment(float bottomY)
{
    Color3B tint = Color3B::WHITE;
    if (isClimbable()) tint = Color3B(155, 185, 205);
    Node* visual = nullptr;
    Sprite* sprite = nullptr;
    if (FileUtils::getInstance()->isFileExist(Assets::ICE_WALL)) sprite = Sprite::create(Assets::ICE_WALL);
    if (sprite)
    {
        sprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        sprite->setScale(Config::ICE_WALL_SCALE);
        sprite->setColor(tint);
        visual = sprite;
    }
    else
    {
        auto placeholder = DrawNode::create();
        const float halfWidth = Config::ICE_WALL_WIDTH / 2;
        Color4F color(0.45f, 0.8f, 1.0f, 1.0f);
        if (isClimbable()) color = Color4F(tint);
        placeholder->drawSolidRect(Vec2(-halfWidth, 0), Vec2(halfWidth, Config::ICE_WALL_HEIGHT), color);
        visual = placeholder;
    }
    visual->setPositionY(bottomY);
    addChild(visual);
    return visual;
}

Rect IceWall::getWorldRect() const
{
    return Rect(getPositionX() - Config::ICE_WALL_WIDTH / 2, getPositionY(),
                Config::ICE_WALL_WIDTH, _segments * Config::ICE_WALL_HEIGHT);
}

float IceWall::getTopY() const
{
    return getPositionY() + _segments * Config::ICE_WALL_HEIGHT;
}

void IceWall::breakWall()
{
    if (isClimbable() || _broken) return;

    _broken = true;
    getPhysicsBody()->setEnabled(false);
    SoundManager::getInstance().playSfx(Assets::SFX_ICE_BREAK);

    const float shakeTime = Config::ICE_WALL_SHAKE_TIME;
    const float shakeAngle = Config::ICE_WALL_SHAKE_ANGLE;
    _visual->runAction(Sequence::create(
        RotateTo::create(shakeTime, -shakeAngle),
        RotateTo::create(shakeTime, shakeAngle),
        FadeOut::create(Config::ICE_WALL_FADE_TIME), Hide::create(), nullptr));
}

void IceWall::reset()
{
    if (!_broken) return;

    _broken = false;
    _visual->stopAllActions();
    _visual->setRotation(0);
    _visual->setOpacity(255);
    _visual->setVisible(true);
    getPhysicsBody()->setEnabled(true);
}