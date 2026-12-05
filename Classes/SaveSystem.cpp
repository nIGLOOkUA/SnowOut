#include "SaveSystem.h"
#include "cocos2d.h"
USING_NS_CC;

static const char* KEY_EXISTS = "save_exists";
static const char* KEY_LEGACY_CHECKPOINT = "checkpoint";
static const char* KEY_CHECKPOINT = "checkpoint_number";
static const char* KEY_HAS_AXE = "has_axe";
static const char* KEY_HAS_CRAMPONS = "has_crampons";

bool SaveSystem::hasSave()
{
    auto storage = UserDefault::getInstance();
    return storage && storage->getBoolForKey(KEY_EXISTS, false);
}

SaveData SaveSystem::load()
{
    SaveData data;
    auto storage = UserDefault::getInstance();
    if (!storage || !storage->getBoolForKey(KEY_EXISTS, false)) return data;
    data.exists = true;
    const int checkpoint = storage->getIntegerForKey(KEY_CHECKPOINT, 0);
    if (checkpoint >= 1 && checkpoint <= 4)
        data.checkpoint = checkpoint;
    else
    {
        const int oldCheckpoint = storage->getIntegerForKey(KEY_LEGACY_CHECKPOINT, 0);
        if (oldCheckpoint >= 0 && oldCheckpoint <= 3)
            data.checkpoint = oldCheckpoint + 1;
    }
    data.hasAxe = storage->getBoolForKey(KEY_HAS_AXE, false);
    data.hasCrampons = storage->getBoolForKey(KEY_HAS_CRAMPONS, false);
    return data;
}

bool SaveSystem::save(const SaveData& data)
{
    auto storage = UserDefault::getInstance();
    if (!storage || data.checkpoint < 1 || data.checkpoint > 4) return false;

    storage->setIntegerForKey(KEY_CHECKPOINT, data.checkpoint);
    storage->setBoolForKey(KEY_HAS_AXE, data.hasAxe);
    storage->setBoolForKey(KEY_HAS_CRAMPONS, data.hasCrampons);
    storage->setBoolForKey(KEY_EXISTS, true);
    storage->deleteValueForKey(KEY_LEGACY_CHECKPOINT);
    storage->flush();

    const auto stored = load();
    return stored.exists && storage->getIntegerForKey(KEY_CHECKPOINT, 0) == data.checkpoint
        && stored.hasAxe == data.hasAxe && stored.hasCrampons == data.hasCrampons;
}

void SaveSystem::clear()
{
    auto storage = UserDefault::getInstance();
    if (!storage) return;

    storage->deleteValueForKey(KEY_EXISTS);
    storage->deleteValueForKey(KEY_CHECKPOINT);
    storage->deleteValueForKey(KEY_LEGACY_CHECKPOINT);
    storage->deleteValueForKey(KEY_HAS_AXE);
    storage->deleteValueForKey(KEY_HAS_CRAMPONS);
    storage->flush();
}