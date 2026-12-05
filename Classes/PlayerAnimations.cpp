#include "PlayerAnimations.h"
#include "Assets.h"
#include "Config.h"
#include "cocos2d.h"
USING_NS_CC;

namespace
{
    SpriteFrame* loadFrame(const std::string& set, const std::string& name)
    {
        auto cache = SpriteFrameCache::getInstance();
        const auto key = set + "_" + name;

        const auto path = Assets::playerFrame(set, name);
        Texture2D* texture = nullptr;
        if (FileUtils::getInstance()->isFileExist(path))
            texture = Director::getInstance()->getTextureCache()->addImage(path);
        if (!texture) return nullptr;

        const auto size = texture->getContentSize();
        auto frame = SpriteFrame::createWithTexture(texture, Rect(0, 0, size.width, size.height));
        cache->addSpriteFrame(frame, key);
        return frame;
    }

    void loadAnimation(const std::string& set, const std::string& name, int count, float delay)
    {
        auto cache = AnimationCache::getInstance();
        const auto key = set + "_" + name;
        if (cache->getAnimation(key)) return;

        Vector<SpriteFrame*> frames;
        for (int i = 1; i <= count; ++i)
        {
            if (auto frame = loadFrame(set, name + "_" + std::to_string(i)))
                frames.pushBack(frame);
        }
        if (frames.size() == count)
            cache->addAnimation(Animation::createWithSpriteFrames(frames, delay), key);
    }
}

void PlayerAnimations::preload()
{
    const char* sets[] = {Assets::PLAYER_SET_BASE, Assets::PLAYER_SET_AXE,
                         Assets::PLAYER_SET_CRAMPONS, Assets::PLAYER_SET_FULL};
    const char* poses[] = {"idle", "jump_1", "jump_2", "jump_3", "climb"};
    for (const char* set : sets)
    {
        for (const char* pose : poses)
            loadFrame(set, pose);
        loadAnimation(set, "walk", 7, Config::PLAYER_WALK_FRAME_TIME);
        loadAnimation(set, "run", 8, Config::PLAYER_RUN_FRAME_TIME);
    }
}

Animation* PlayerAnimations::get(const std::string& set, const std::string& name)
{
    return AnimationCache::getInstance()->getAnimation(set + "_" + name);
}

SpriteFrame* PlayerAnimations::frame(const std::string& set, const std::string& name)
{
    return SpriteFrameCache::getInstance()->getSpriteFrameByName(set + "_" + name);
}