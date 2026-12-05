#include "SnowEffect.h"
#include "Assets.h"
#include "Config.h"
USING_NS_CC;

static const float PREWARM_STEP = 0.1f;

bool SnowEffect::init()
{
    if (!Node::init()) return false;

    _particles = ParticleSnow::createWithTotalParticles(Config::SNOW_PARTICLES);
    setupParticles();
    setupTexture();
    addChild(_particles);
    prewarm();

    return true;
}

void SnowEffect::setupParticles()
{
    _particles->setPositionType(ParticleSystem::PositionType::GROUPED);
    _particles->setPosition(Config::DESIGN_W / 2, Config::DESIGN_H + 10);
    _particles->setPosVar(Vec2(Config::DESIGN_W / 2, 0));

    _particles->setSpeed(Config::SNOW_SPEED);
    _particles->setSpeedVar(Config::SNOW_SPEED_VAR);
    _particles->setAngleVar(Config::SNOW_ANGLE_VAR);

    _particles->setLife(Config::SNOW_LIFE);
    _particles->setLifeVar(Config::SNOW_LIFE_VAR);
    _particles->setEmissionRate(Config::SNOW_PARTICLES / Config::SNOW_LIFE);

    _particles->setStartSize(Config::SNOW_SIZE);
    _particles->setStartSizeVar(Config::SNOW_SIZE_VAR);
    _particles->setStartSpinVar(Config::SNOW_SPIN_VAR);
    _particles->setEndSpinVar(Config::SNOW_SPIN_VAR);
    _particles->setEndColor(Color4F(Color3B::WHITE, 0.2f));
}

void SnowEffect::setupTexture()
{
    if (FileUtils::getInstance()->isFileExist(Assets::FX_SNOWFLAKE))
        _particles->setTexture(Director::getInstance()->getTextureCache()->addImage(Assets::FX_SNOWFLAKE));
}

void SnowEffect::prewarm()
{
    int steps = static_cast<int>(Config::SNOW_LIFE / PREWARM_STEP);
    for (int i = 0; i < steps; i++)
        _particles->update(PREWARM_STEP);
}