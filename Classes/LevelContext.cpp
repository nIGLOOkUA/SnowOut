#include "LevelContext.h"
#include "Assets.h"
#include "Campfire.h"
#include "CollapsingBridge.h"
#include "Config.h"
#include "Icicle.h"
#include "IceWall.h"
#include "Platform.h"
#include "Pickup.h"
#include "RoadSection.h"
#include "Spikes.h"
#include "Wall.h"
USING_NS_CC;

Platform* LevelContext::addPlatform(Vec2 leftBottom, int tiles, PlatformType type)
{
    auto platform = Platform::create(leftBottom, tiles, type);
    world->addChild(platform);
    platforms.push_back(platform);
    return platform;
}

IceWall* LevelContext::addBreakableWall(Vec2 bottomCenter)
{
    auto wall = IceWall::createBreakable(bottomCenter);
    if (!wall) return nullptr;
    world->addChild(wall);
    iceWalls.push_back(wall);
    return wall;
}

IceWall* LevelContext::addClimbWall(Vec2 bottomCenter, int segments, int exitDir)
{
    auto wall = IceWall::createClimbable(bottomCenter, segments, exitDir);
    if (!wall) return nullptr;
    world->addChild(wall);
    iceWalls.push_back(wall);
    return wall;
}

const IceWall* LevelContext::findClimbWall(const Rect& playerRect) const
{
    for (auto wall : iceWalls)
    {
        if (wall->isClimbable() && playerRect.getMinY() < wall->getTopY()
            && wall->getWorldRect().intersectsRect(playerRect))
            return wall;
    }
    return nullptr;
}

Pickup* LevelContext::addPickup(PickupType type, Vec2 position)
{
    auto pickup = Pickup::create(type, position);
    if (!pickup) return nullptr;
    world->addChild(pickup);
    pickups.push_back(pickup);
    return pickup;
}

Campfire* LevelContext::addCampfire(Vec2 position, int index)
{
    auto campfire = Campfire::create(position, index);
    if (!campfire) return nullptr;

    world->addChild(campfire);
    campfires.push_back(campfire);
    return campfire;
}

Icicle* LevelContext::addIcicle(Vec2 top)
{
    float groundY = -Config::DESIGN_H;
    for (auto platform : platforms)
    {
        Rect rect = platform->getWorldRect();
        bool below = rect.getMaxY() <= top.y && rect.getMaxY() > groundY;
        if (below && top.x >= rect.getMinX() && top.x <= rect.getMaxX()) groundY = rect.getMaxY();
    }

    auto icicle = Icicle::create(top, groundY);
    world->addChild(icicle);
    icicles.push_back(icicle);
    return icicle;
}

Spikes* LevelContext::addSpikes(Vec2 leftBottom, float width)
{
    auto spike = Spikes::create(leftBottom, width);
    world->addChild(spike);
    spikes.push_back(spike);
    return spike;
}

CollapsingBridge* LevelContext::addBridge(Vec2 leftTop, int planks)
{
    auto bridge = CollapsingBridge::create(leftTop, planks);
    world->addChild(bridge);
    bridges.push_back(bridge);
    return bridge;
}

void LevelContext::addDeathZone(Rect area)
{
    deathZones.push_back(area);
}

Sprite* LevelContext::addDecor(const char* path, Vec2 position, float scale, int z)
{
    if (!FileUtils::getInstance()->isFileExist(path)) return nullptr;

    auto sprite = Sprite::create(path);
    sprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
    sprite->setPosition(position);
    sprite->setScale(scale);
    sprite->setColor(Color3B(Config::DECOR_TINT, Config::DECOR_TINT, Config::DECOR_TINT));
    world->addChild(sprite, z);
    return sprite;
}

Wall* LevelContext::addWall(Vec2 leftBottom, Size size, const char* texture, float spriteOffsetX)
{
    auto wall = Wall::create(leftBottom, size, texture, spriteOffsetX);
    world->addChild(wall, Config::WALL_Z);
    return wall;
}

void LevelContext::addTunnel(Rect area)
{
    auto dark = LayerColor::create(Color4B(18, 22, 30, 255), area.size.width, area.size.height);
    dark->setPosition(area.origin);
    world->addChild(dark, Config::TUNNEL_Z - 1);

    if (!FileUtils::getInstance()->isFileExist(Assets::CLIFF_WALL)) return;

    auto background = Sprite::create(Assets::CLIFF_WALL);
    Texture2D::TexParams repeat = { GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_REPEAT };
    background->getTexture()->setTexParameters(repeat);
    background->setTextureRect(Rect(0, 0, area.size.width / Config::PLATFORM_SCALE, area.size.height / Config::PLATFORM_SCALE));
    background->setScale(Config::PLATFORM_SCALE);
    background->setAnchorPoint(Vec2::ANCHOR_BOTTOM_LEFT);
    background->setPosition(area.origin);
    background->setColor(Color3B(Config::TUNNEL_BG_TINT, Config::TUNNEL_BG_TINT, Config::TUNNEL_BG_TINT));
    world->addChild(background, Config::TUNNEL_Z);
}

void LevelContext::resetAll()
{
    if (road) road->resetAll();
    for (auto child : world->getChildren())
    {
        if (auto object = dynamic_cast<GameObject*>(child)) object->reset();
    }
}

void LevelContext::updateTriggers(const Rect& playerRect, float dt)
{
    for (const auto& area : deathZones)
    {
        if (!area.intersectsRect(playerRect)) continue;

        if (onDeathZoneTouched) onDeathZoneTouched();
        return;
    }

    for (auto spike : spikes)
    {
        if (!spike->getWorldRect().intersectsRect(playerRect)) continue;

        if (onDeathZoneTouched) onDeathZoneTouched();
        return;
    }

    for (auto icicle : icicles)
    {
        icicle->update(dt, playerRect);
        if (!icicle->isFalling() || !icicle->getHitRect().intersectsRect(playerRect)) continue;

        if (onDeathZoneTouched) onDeathZoneTouched();
        return;
    }

    Rect feetRect(playerRect.origin.x, playerRect.origin.y - Config::FEET_RECT_HALF_HEIGHT,
                  playerRect.size.width, 2 * Config::FEET_RECT_HALF_HEIGHT);
    for (auto bridge : bridges) bridge->update(dt, feetRect);

    for (auto it = campfires.rbegin(); it != campfires.rend(); ++it)
    {
        if ((*it)->getIndex() == Config::DRIVING_CHECKPOINT) continue;
        if (!(*it)->getWorldRect().intersectsRect(playerRect)) continue;

        if (onCampfireTouched) onCampfireTouched(*it);
        break;
    }

    if (!onPickupTouched) return;
    for (auto pickup : pickups)
    {
        if (!pickup->isCollected() && pickup->getWorldRect().intersectsRect(playerRect))
            onPickupTouched(pickup);
    }
}

Campfire* LevelContext::getCheckpoint(int index) const
{
    for (auto campfire : campfires)
        if (campfire->getIndex() == index) return campfire;
    return nullptr;
}

int LevelContext::zoneAt(Vec2 point)
{
    for (int i = 0; i < (int)zoneBounds.size(); i++)
        if (zoneBounds[i].containsPoint(point)) return i;

    for (int i = (int)zoneBounds.size() - 1; i > 0; i--)
        if (point.x >= zoneBounds[i].getMinX()) return i;

    return 0;
}