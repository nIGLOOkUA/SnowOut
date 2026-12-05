#include "Platform.h"
#include "Assets.h"
#include "Config.h"
USING_NS_CC;

Platform* Platform::create(Vec2 leftBottom, int tiles, PlatformType type, bool solid)
{
    auto platform = new Platform();
    if (platform->init(leftBottom, tiles, type, solid))
    {
        platform->autorelease();
        return platform;
    }
    delete platform;
    return nullptr;
}

bool Platform::init(Vec2 leftBottom, int tiles, PlatformType type, bool solid)
{
    if (!Node::init()) return false;

    _type = type;
    _tiles = tiles;

    setPosition(leftBottom);
    setContentSize(Size(Config::PLATFORM_TILE_W * tiles, Config::PLATFORM_TILE_H));
    setTag(static_cast<int>(type));

    addSprites();
    if (solid) addBody();

    return true;
}

void Platform::addSprites()
{
    const bool isIce = _type == PlatformType::Ice;
    const char* path = Assets::PLATFORM_ROCK;
    float topPadding = Config::ROCK_SPRITE_TOP_PADDING;
    if (isIce)
    {
        path = Assets::PLATFORM_ICE;
        topPadding = Config::ICE_SPRITE_TOP_PADDING;
    }
    auto files = FileUtils::getInstance();
    const bool notify = files->isPopupNotify();
    files->setPopupNotify(false);
    const auto resolvedPath = files->fullPathForFilename(path);
    files->setPopupNotify(notify);
    Texture2D* texture = nullptr;
    if (!resolvedPath.empty())
        texture = Director::getInstance()->getTextureCache()->addImage(resolvedPath);
    if (!texture)
    {
        auto fallback = DrawNode::create();
        const auto size = getContentSize();
        Color4F color(0.25f, 0.29f, 0.33f, 1.0f);
        if (isIce) color = Color4F(0.58f, 0.82f, 0.95f, 1.0f);
        fallback->drawSolidRect(Vec2::ZERO, Vec2(size.width, size.height), color);
        addChild(fallback);
        return;
    }

    for (int i = 0; i < _tiles; i++)
    {
        auto sprite = Sprite::createWithTexture(texture);
        sprite->setScale(Config::PLATFORM_SCALE);
        sprite->setAnchorPoint(Vec2::ANCHOR_BOTTOM_LEFT);
        sprite->setPosition(Config::PLATFORM_TILE_W * i, topPadding * Config::PLATFORM_SCALE);
        addChild(sprite);
    }
}

void Platform::addBody()
{
    auto body = PhysicsBody::createBox(getContentSize(), PhysicsMaterial(1, 0, 0));
    body->setDynamic(false);
    if (_type == PlatformType::Ice) body->setCategoryBitmask(CAT_ICE);
    else body->setCategoryBitmask(CAT_GROUND);
    body->setCollisionBitmask(CAT_PLAYER);
    setPhysicsBody(body);
}