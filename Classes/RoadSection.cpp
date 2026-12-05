#include "RoadSection.h"
#include "Config.h"
#include "Platform.h"
#include "Pickup.h"
#include "Car.h"
#include <algorithm>

RoadSection* RoadSection::create(Vec2 left, int tiles)
{
    auto road = new RoadSection();
    if (road->init(left, tiles))
    {
        road->autorelease();
        return road;
    }
    delete road;
    return nullptr;
}

bool RoadSection::init(Vec2 left, int tiles)
{
    if (!Node::init()) return false;
    _start = left + Vec2(Config::DRIVING_START_X, 0);
    _endX = left.x + tiles * Config::PLATFORM_TILE_W;
    _laneY[0] = left.y;
    _laneY[1] = left.y + Config::ROAD_LANE_WIDTH;

    const float nearEdge = left.y - Config::ROAD_FRONT_MARGIN;
    const float farEdge = getFarEdgeY();
    const float divider = nearEdge + Config::ROAD_LANE_WIDTH;
    const float mark = Config::ROAD_MARK_WIDTH;
    auto base = Platform::create(left - Vec2(0, Config::PLATFORM_TILE_H), tiles, PlatformType::Rock);
    addChild(base, -2);

    auto surface = DrawNode::create();
    surface->drawSolidRect(Vec2(left.x, nearEdge), Vec2(_endX, farEdge),
                           Color4F(0.27f, 0.32f, 0.37f, 1.0f));
    const Color4F edgeColor(0.75f, 0.82f, 0.87f, 1.0f);
    surface->drawSolidRect(Vec2(left.x, nearEdge), Vec2(_endX, nearEdge + mark), edgeColor);
    surface->drawSolidRect(Vec2(left.x, farEdge - mark), Vec2(_endX, farEdge), edgeColor);
    for (float x = left.x; x < _endX; x += Config::ROAD_DASH_LENGTH + Config::ROAD_DASH_GAP)
    {
        surface->drawSolidRect(Vec2(x, divider - mark / 2),
                               Vec2(std::min(x + Config::ROAD_DASH_LENGTH, _endX), divider + mark / 2),
                               edgeColor);
    }
    addChild(surface, -1);
    return true;
}

float RoadSection::getFarEdgeY() const
{
    return _laneY[1] + Config::ROAD_LANE_WIDTH - Config::ROAD_FRONT_MARGIN;
}

void RoadSection::addObstacle(ObstacleType type, int lane, float x)
{
    auto obstacle = RoadObstacle::create(type, lane, Vec2(x, _laneY[lane]));
    addChild(obstacle, 1 - lane);
    _obstacles.push_back(obstacle);
}

void RoadSection::addFuelCan(int lane, float x)
{
    const float y = _laneY[lane] - Config::ROAD_FRONT_MARGIN + Config::ROAD_LANE_WIDTH / 2;
    auto can = Pickup::create(PickupType::Fuel, Vec2(x, y));
    if (!can) return;
    can->setScale(Config::ROAD_FUEL_CAN_SCALE);
    addChild(can, 1 - lane);
    _fuelCans.push_back(can);
}

static bool touchesFuelCan(const Rect& before, const Rect& after, const Rect& can)
{
    if (after.getMaxX() < can.getMinX() || before.getMinX() > can.getMaxX()) return false;

    const float dx = after.getMinX() - before.getMinX();
    float enter = 0.0f;
    float leave = 1.0f;
    if (dx > 0.0f)
    {
        enter = std::max(0.0f, (can.getMinX() - before.getMaxX()) / dx);
        leave = std::min(1.0f, (can.getMaxX() - before.getMinX()) / dx);
    }
    const float dy = after.getMinY() - before.getMinY();
    const float enterY = before.getMinY() + dy * enter;
    const float leaveY = before.getMinY() + dy * leave;
    return std::min(enterY, leaveY) <= can.getMaxY() &&
           std::max(enterY, leaveY) + before.size.height >= can.getMinY();
}

bool RoadSection::hitsObstacle(const Rect& before, const Rect& after, const RoadObstacle& obstacle) const
{
    const auto hit = obstacle.getHitRect();
    if (after.getMaxX() < hit.getMinX() || before.getMinX() > hit.getMaxX()) return false;

    // Check lane occupancy during the part of the frame that overlaps the obstacle in X.
    const float dx = after.getMinX() - before.getMinX();
    float enter = 0.0f;
    float leave = 1.0f;
    if (dx > 0.0f)
    {
        enter = std::max(0.0f, (hit.getMinX() - before.getMaxX()) / dx);
        leave = std::min(1.0f, (hit.getMaxX() - before.getMinX()) / dx);
    }
    const float dy = after.getMinY() - before.getMinY();
    const float enterY = before.getMinY() + dy * enter;
    const float leaveY = before.getMinY() + dy * leave;
    const float middle = (_laneY[0] + _laneY[1]) / 2;
    if (obstacle.getLane() == 0) return std::min(enterY, leaveY) <= middle;
    return std::max(enterY, leaveY) >= middle;
}

int RoadSection::update(float dt, Car* car)
{
    if (car->getState() != CarState::Driving) return 0;

    const auto before = car->getHitRect();
    car->update(dt);
    const auto after = car->getHitRect();
    for (auto obstacle : _obstacles)
    {
        if (obstacle->isDestroyed() || !hitsObstacle(before, after, *obstacle)) continue;
        if (obstacle->isIceWall() && random(0.0f, 1.0f) < Config::ICE_WALL_BREAK_CHANCE)
        {
            obstacle->shatter();
            continue;
        }

        car->setPositionX(std::min(car->getPositionX(),
                                   obstacle->getHitRect().getMinX() - after.size.width / 2));
        car->crash();
        if (onCrash) onCrash();
        return 0;
    }

    int collected = 0;
    for (auto can : _fuelCans)
    {
        if (can->isCollected() || !touchesFuelCan(before, after, can->getWorldRect())) continue;
        can->collect();
        ++collected;
    }
    return collected;
}

void RoadSection::resetAll()
{
    for (auto obstacle : _obstacles) obstacle->reset();
    for (auto can : _fuelCans) can->reset();
}