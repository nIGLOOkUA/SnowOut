#include "Zones.h"
#include "Config.h"
#include "RoadSection.h"
#include "WeatherStation.h"

void buildZone4(LevelContext& ctx)
{
    ctx.zoneBounds[3] = Rect(Config::ROAD_WORLD_X, Config::ROAD_WORLD_Y,
                             Config::ROAD_TILE_COUNT * Config::PLATFORM_TILE_W, Config::ROAD_ZONE_H);
    const auto origin = ctx.zoneBounds[3].origin;
    const Vec2 left = origin + Vec2(0, Config::DRIVING_FLOOR_Y);
    ctx.road = RoadSection::create(left, Config::ROAD_TILE_COUNT);
    ctx.world->addChild(ctx.road, -2);

    ctx.addCampfire(left + Vec2(Config::ROAD_CAMPFIRE_X, 0), 4);
    const auto gap = Config::ROAD_OBSTACLE_GAP;
    const auto first = left.x + Config::ROAD_FIRST_OBSTACLE_X;
    ctx.road->addObstacle(ObstacleType::Tree, 0, first);
    ctx.road->addObstacle(ObstacleType::Tree, 1, first + gap);
    ctx.road->addObstacle(ObstacleType::IceWall, 0, first + 2 * gap);
    ctx.road->addObstacle(ObstacleType::Tree, 1, first + 3 * gap);
    ctx.road->addObstacle(ObstacleType::Tree, 0, first + 4 * gap);
    ctx.road->addObstacle(ObstacleType::IceWall, 1, first + 5 * gap);
    ctx.road->addObstacle(ObstacleType::Tree, 0, first + 6 * gap);
    ctx.road->addObstacle(ObstacleType::IceWall, 1, first + 7 * gap);
    ctx.road->addObstacle(ObstacleType::Tree, 0, first + 8 * gap);
    ctx.road->addObstacle(ObstacleType::Tree, 1, first + 9 * gap);
    ctx.road->addObstacle(ObstacleType::IceWall, 0, first + 10 * gap);
    ctx.road->addObstacle(ObstacleType::Tree, 1, first + 11 * gap);
    ctx.road->addObstacle(ObstacleType::Tree, 0, first + 12 * gap);

    const float fuelCanOffset = 170.0f;
    ctx.road->addFuelCan(0, first + fuelCanOffset);
    ctx.road->addFuelCan(0, first + 2 * gap + fuelCanOffset);
    ctx.road->addFuelCan(0, first + 4 * gap + fuelCanOffset);
    ctx.road->addFuelCan(1, first + 7 * gap + fuelCanOffset);
    ctx.road->addFuelCan(1, first + 9 * gap + fuelCanOffset);
    ctx.road->addFuelCan(1, first + 11 * gap + fuelCanOffset);

    ctx.station = WeatherStation::create(Vec2(ctx.road->getEndX() - Config::STATION_STOP_OFFSET_X,
                                              ctx.road->getFarEdgeY()));
    ctx.world->addChild(ctx.station, -1);
}