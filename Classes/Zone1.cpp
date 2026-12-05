#include "Zones.h"
#include "Assets.h"
#include "Config.h"
#include "Platform.h"
#include "Pickup.h"

void buildZone1(LevelContext& ctx)
{
    ctx.zoneBounds[0] = Rect(0, 0, 6000, 2160);

    const float floorTop = Config::PLATFORM_TILE_H;

    ctx.addPlatform(Vec2(0, 0), 6, PlatformType::Rock);
    ctx.addPlatform(Vec2(1728, 0), 1, PlatformType::Rock);
    ctx.addPlatform(Vec2(1984, 0), 2, PlatformType::Ice);
    ctx.addPlatform(Vec2(3072, 0), 12, PlatformType::Rock);

    ctx.addPlatform(Vec2(900, floorTop), 1, PlatformType::Rock);    
    ctx.addPlatform(Vec2(1156, floorTop + 64), 1, PlatformType::Rock);

    const auto upperPlatform = ctx.addPlatform(Vec2(1740, 330), 1, PlatformType::Rock);

    ctx.addBridge(Vec2(2496, floorTop), 6);

    ctx.addPlatform(Vec2(3136, floorTop), 1, PlatformType::Rock);

    ctx.addTunnel(Rect(3456, floorTop, 814, 224));
    ctx.addPickup(PickupType::Axe, Vec2(3700, floorTop + Config::ITEM_TRIGGER_SIZE / 2));
    ctx.addPlatform(Vec2(3456, 234), 4, PlatformType::Rock);
    ctx.addWall(Vec2(4264, floorTop), Size(108, 216), Assets::TUNNEL_WALL_RIGHT, -20);
    ctx.addWall(Vec2(4372, floorTop), Size(108, 216), Assets::TUNNEL_WALL_LEFT, 0);

    ctx.addPlatform(Vec2(4544, 404), 2, PlatformType::Rock);
    const auto exitPlatform = ctx.addPlatform(Vec2(5120, 584), 3, PlatformType::Rock);
    const auto exitBounds = exitPlatform->getWorldRect();
    ctx.addBreakableWall(Vec2(exitBounds.getMidX(), exitBounds.getMaxY()));

    ctx.addSpikes(Vec2(680, floorTop), 128);
    ctx.addSpikes(Vec2(2200, floorTop), 128);
    ctx.addSpikes(Vec2(4800, 468), 128);

    ctx.addIcicle(Vec2(upperPlatform->getWorldRect().getMaxX() - Config::ICICLE_WIDTH / 2, 350));
    ctx.addIcicle(Vec2(3960, 244));

    const float decorTop = floorTop - Config::DECOR_SINK;
    const float tentY = decorTop - Config::TENT_BOTTOM_PADDING * Config::TENT_SCALE;
    const float treeY = decorTop - Config::TREE_BOTTOM_PADDING * Config::TREE_SCALE;
    const float pileY = decorTop - Config::SNOW_PILE_BOTTOM_PADDING * Config::SNOW_PILE_SCALE;

    ctx.addDecor(Assets::TENT_WRECK, Vec2(120, tentY), Config::TENT_SCALE);
    ctx.addDecor(Assets::TREE, Vec2(640, treeY), Config::TREE_SCALE);
    ctx.addDecor(Assets::SNOW_PILE, Vec2(520, pileY), Config::SNOW_PILE_SCALE);
    ctx.addDecor(Assets::TREE, Vec2(1850, treeY), Config::TREE_SCALE);
    ctx.addDecor(Assets::TREE, Vec2(4800, treeY), Config::TREE_SCALE);
    ctx.addDecor(Assets::SNOW_PILE, Vec2(5400, pileY), Config::SNOW_PILE_SCALE);

    ctx.addCampfire(Vec2(Config::FIRST_CAMPFIRE_X, floorTop), 1);
    ctx.addDeathZone(Rect(-Config::DESIGN_W, -Config::DESIGN_H,
                          ctx.zoneBounds[0].size.width + 2 * Config::DESIGN_W, Config::DESIGN_H));
}