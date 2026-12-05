#include "RoadObstacle.h"
#include "Assets.h"
#include "Config.h"
#include "SoundManager.h"

RoadObstacle* RoadObstacle::create(ObstacleType type, int lane, Vec2 position)
{
    auto obstacle = new RoadObstacle();
    if (obstacle->init(type, lane, position))
    {
        obstacle->autorelease();
        return obstacle;
    }
    delete obstacle;
    return nullptr;
}

bool RoadObstacle::init(ObstacleType type, int lane, Vec2 position)
{
    if (!GameObject::init()) return false;
    _type = type;
    _lane = lane;
    setPosition(position);

    const char* path = Assets::TREE;
    if (isIceWall()) path = Assets::ICE_WALL;
    Sprite* sprite = nullptr;
    if (FileUtils::getInstance()->isFileExist(path)) sprite = Sprite::create(path);
    if (sprite)
    {
        sprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        sprite->setScaleX(getHitRect().size.width / sprite->getContentSize().width);
        sprite->setScaleY(Config::ROAD_OBSTACLE_VISUAL_H / sprite->getContentSize().height);
        _visual = sprite;
    }
    else
    {
        const float width = getHitRect().size.width;
        const float height = Config::ROAD_OBSTACLE_VISUAL_H;
        auto marker = DrawNode::create();
        if (isIceWall())
            marker->drawSolidRect(Vec2(-width / 2, 0), Vec2(width / 2, height),
                                  Color4F(0.58f, 0.82f, 0.95f, 1.0f));
        else
            marker->drawTriangle(Vec2(-width / 2, 0), Vec2(width / 2, 0),
                                 Vec2(0, height), Color4F(0.16f, 0.36f, 0.28f, 1.0f));
        _visual = marker;
    }
    addChild(_visual);
    return true;
}

Rect RoadObstacle::getHitRect() const
{
    float width = Config::ROAD_TREE_HIT_W;
    float height = Config::ROAD_TREE_H;
    if (isIceWall())
    {
        width = Config::ICE_WALL_WIDTH;
        height = Config::ICE_WALL_HEIGHT;
    }
    return Rect(getPositionX() - width / 2, getPositionY(), width, height);
}

void RoadObstacle::shatter()
{
    if (!isIceWall() || _destroyed) return;
    _destroyed = true;
    _visual->runAction(Sequence::create(FadeOut::create(Config::ICE_WALL_FADE_TIME),
                                       Hide::create(), nullptr));
    SoundManager::getInstance().playSfx(Assets::SFX_ICE_BREAK);
}

void RoadObstacle::reset()
{
    _destroyed = false;
    _visual->stopAllActions();
    _visual->setOpacity(255);
    _visual->setVisible(true);
}