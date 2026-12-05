#ifndef LEVEL_CONTEXT_H
#define LEVEL_CONTEXT_H
#include <functional>
#include <vector>
#include "cocos2d.h"
USING_NS_CC;

class Platform;
class IceWall;
class Pickup;
class Campfire;
class Icicle;
class Spikes;
class CollapsingBridge;
class Wall;
class Hangar;
class RoadSection;
class WeatherStation;

enum class PlatformType;
enum class PickupType;

class LevelContext
{
public:
    Node* world = nullptr;
    std::vector<Platform*> platforms;
    std::vector<IceWall*> iceWalls;
    std::vector<Pickup*> pickups;
    std::vector<Campfire*> campfires;
    std::vector<Icicle*> icicles;
    std::vector<Spikes*> spikes;
    std::vector<CollapsingBridge*> bridges;
    std::vector<Rect> deathZones;
    std::vector<Rect> zoneBounds = std::vector<Rect>(4);
    Rect worldBounds;
    Hangar* hangar = nullptr;
    RoadSection* road = nullptr;
    WeatherStation* station = nullptr;
    Platform* addPlatform(Vec2 leftBottom, int tiles, PlatformType type);
    IceWall* addBreakableWall(Vec2 bottomCenter);
    IceWall* addClimbWall(Vec2 bottomCenter, int segments, int exitDir);
    const IceWall* findClimbWall(const Rect& playerRect) const;
    Pickup* addPickup(PickupType type, Vec2 position);
    Campfire* addCampfire(Vec2 position, int index);
    Icicle* addIcicle(Vec2 top);
    Spikes* addSpikes(Vec2 leftBottom, float width);
    CollapsingBridge* addBridge(Vec2 leftTop, int planks);
    void addDeathZone(Rect area);
    Sprite* addDecor(const char* path, Vec2 position, float scale, int z = -10);
    Wall* addWall(Vec2 leftBottom, Size size, const char* texture, float spriteOffsetX);
    void addTunnel(Rect area);
    void resetAll();
    void updateTriggers(const Rect& playerRect, float dt);
    Campfire* getCheckpoint(int index) const;
    int zoneAt(Vec2 point);
    std::function<void()> onDeathZoneTouched;
    std::function<void(Campfire*)> onCampfireTouched;
    std::function<void(Pickup*)> onPickupTouched;
};

#endif