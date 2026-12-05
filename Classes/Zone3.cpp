#include "Zones.h"
#include "Assets.h"
#include "Config.h"
#include "Hangar.h"
#include "Pickup.h"
#include "Platform.h"

void buildZone3(LevelContext& ctx)
{
    const float zoneStartX = 12000.0f;
    const float roadX = Config::ROAD_WORLD_X;
    const float hangarSurfaceY = Config::ROAD_WORLD_Y + Config::DRIVING_FLOOR_Y;
    const float tileWidth = Config::PLATFORM_TILE_W;
    const float tileHeight = Config::PLATFORM_TILE_H;

    const Rect zone2Exit = ctx.platforms.back()->getWorldRect();
    const float entryX = zone2Exit.getMaxX();
    const float entryY = zone2Exit.getMaxY();
    const float mountainBaseY = entryY - Config::DESIGN_H;
    ctx.zoneBounds[2] = Rect(zoneStartX, entryY, roadX - zoneStartX, 2400);

    ctx.addTunnel(Rect(entryX, mountainBaseY, 3 * tileWidth,
                       entryY - mountainBaseY));
    ctx.addPlatform(Vec2(entryX, entryY - tileHeight), 3, PlatformType::Rock);
    ctx.addCampfire(Vec2(entryX + 140, entryY), 3);

    const float firstJumpX = entryX + 3 * tileWidth + 72;
    const float firstJumpY = entryY + 144;
    ctx.addTunnel(Rect(firstJumpX, mountainBaseY, 2 * tileWidth,
                       firstJumpY - mountainBaseY));
    ctx.addPlatform(Vec2(firstJumpX, firstJumpY - tileHeight), 2, PlatformType::Ice);

    const float ledgeGap = 8.0f;
    const float wallInset = 24.0f;
    const float climbRise = 420.0f;

    const float firstWallX = firstJumpX + 2 * tileWidth - wallInset;
    const float firstClimbRightX = firstWallX - wallInset - ledgeGap;
    const float firstClimbX = firstClimbRightX - 3 * tileWidth;
    const float firstClimbY = firstJumpY + climbRise;
    ctx.addClimbWall(Vec2(firstWallX, firstJumpY), 2, -1);
    ctx.addTunnel(Rect(firstClimbX, mountainBaseY, firstWallX + wallInset - firstClimbX,
                       firstClimbY - mountainBaseY));
    ctx.addPlatform(Vec2(firstClimbX, firstClimbY - tileHeight), 3, PlatformType::Rock);

    const float secondJumpRightX = firstClimbX - 64;
    const float secondJumpX = secondJumpRightX - 2 * tileWidth;
    const float secondJumpY = firstClimbY + 128;
    ctx.addTunnel(Rect(secondJumpX, mountainBaseY, 2 * tileWidth,
                       secondJumpY - mountainBaseY));
    ctx.addPlatform(Vec2(secondJumpX, secondJumpY - tileHeight), 2, PlatformType::Ice);


    const float secondWallX = secondJumpRightX - wallInset;
    const float secondClimbX = secondJumpRightX + ledgeGap;
    const float secondClimbY = secondJumpY + climbRise;
    ctx.addClimbWall(Vec2(secondWallX, secondJumpY), 2, 1);
    ctx.addTunnel(Rect(secondWallX - wallInset, mountainBaseY,
                       5 * tileWidth + ledgeGap + 2 * wallInset, secondClimbY - mountainBaseY));
    ctx.addPlatform(Vec2(secondClimbX, secondClimbY - tileHeight), 5, PlatformType::Rock);
    const float ridgeX = secondClimbX + 5 * tileWidth + 96;
    ctx.addTunnel(Rect(ridgeX, mountainBaseY, 5 * tileWidth,
                       secondClimbY - mountainBaseY));
    ctx.addPlatform(Vec2(ridgeX, secondClimbY - tileHeight), 5, PlatformType::Ice);

    const float summitX = ridgeX + 5 * tileWidth + 72;
    ctx.addTunnel(Rect(summitX, mountainBaseY, 3 * tileWidth,
                       hangarSurfaceY - mountainBaseY));
    ctx.addPlatform(Vec2(summitX, hangarSurfaceY - tileHeight), 3, PlatformType::Rock);
    const float hangarApproachX = roadX - Config::HANGAR_APPROACH_TILES * tileWidth;
    const float summitEndX = summitX + 3 * tileWidth;
    const float islandX = (summitEndX + hangarApproachX - tileWidth) / 2;
    ctx.addTunnel(Rect(islandX, mountainBaseY, tileWidth,
                       hangarSurfaceY - mountainBaseY));
    ctx.addPlatform(Vec2(islandX, hangarSurfaceY - tileHeight), 1, PlatformType::Rock);

    const float treeOffset = Config::DECOR_SINK + Config::TREE_BOTTOM_PADDING * Config::TREE_SCALE;
    ctx.addDecor(Assets::TREE, Vec2(entryX + 440, entryY - treeOffset), Config::TREE_SCALE);
    ctx.addDecor(Assets::TREE, Vec2(firstClimbX + 370, firstClimbY - treeOffset), Config::TREE_SCALE);
    const float pileOffset = Config::DECOR_SINK + Config::SNOW_PILE_BOTTOM_PADDING * Config::SNOW_PILE_SCALE;
    ctx.addDecor(Assets::SNOW_PILE, Vec2(secondClimbX + 420, secondClimbY - pileOffset), Config::SNOW_PILE_SCALE);
    ctx.addDecor(Assets::SNOW_PILE, Vec2(summitX + 480, hangarSurfaceY - pileOffset), Config::SNOW_PILE_SCALE);

    const float deathY = entryY - 460;
    ctx.addDeathZone(Rect(zoneStartX, 0, roadX - zoneStartX, deathY));

    ctx.addTunnel(Rect(hangarApproachX, mountainBaseY, Config::HANGAR_APPROACH_TILES * tileWidth,
                       hangarSurfaceY - mountainBaseY));
    ctx.addPlatform(Vec2(hangarApproachX, hangarSurfaceY - tileHeight),
                    Config::HANGAR_APPROACH_TILES, PlatformType::Rock);
    const Vec2 carPark(roadX + Config::HANGAR_CAR_X, hangarSurfaceY);
    ctx.hangar = Hangar::create(carPark, roadX + Config::HANGAR_GATE_X);
    ctx.world->addChild(ctx.hangar, -1);
    ctx.addPickup(PickupType::Fuel, carPark + Vec2(Config::HANGAR_FUEL_OFFSET_X, Config::ITEM_TRIGGER_SIZE / 2));
}