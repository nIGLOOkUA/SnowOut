#ifndef PLAYER_H
#define PLAYER_H
#include "cocos2d.h"
#include "Config.h"
#include <functional>

class InputController;
class IceWall;

class Player : public cocos2d::Node
{
public:
    CREATE_FUNC(Player);
    void updateMovement(float dt, const InputController& input, cocos2d::PhysicsWorld& world,
                        const IceWall* climbWall);
    float energyRatio() const;
    void setGear(bool axe, bool crampons);
    void giveAxe();
    void giveCrampons();
    bool hasAxe() const { return _hasAxe; }
    bool hasCrampons() const { return _hasCrampons; }
    bool isClimbing() const { return _climbWall != nullptr; }
    bool isDead() const { return _dead; }
    float healthRatio() const { return _health / Config::HEALTH_MAX; }
    cocos2d::Rect getBodyRect() const;
    void die();
    void takeDamage(float amount);
    void healFull();
    void respawnAt(cocos2d::Vec2 position);
    void setInCar(bool inCar);
    std::function<void()> onDied;
    std::function<void(float)> onLanded;
private:
    enum class Movement { Idle, Walk, Run, JumpStart, Airborne, Falling, Land, Climb };
    bool init() override;
    bool updateClimb(float dt, const InputController& input, int direction, const IceWall* nearbyWall);
    void stopClimbing();
    int groundCategory(cocos2d::PhysicsWorld& world) const;
    float limitSpeedByWalls(float speed, float dt, cocos2d::PhysicsWorld& world) const;
    const char* gearSet() const;
    Movement updateVerticalMovement(float dt, bool jumpRequested, bool hasSupport,
                                    cocos2d::Vec2& velocity, Movement groundMovement);
    void setMovementAnimation(Movement movement, bool refresh = false);
    cocos2d::Sprite* _sprite = nullptr;
    Movement _movement = Movement::Idle;
    bool _running = false;
    bool _grounded = false;
    bool _hasAxe = false;
    bool _hasCrampons = false;
    const IceWall* _climbWall = nullptr;
    bool _climbNeedsRelease = false;
    float _climbExitSpeed = 0.0f;
    float _poseTime = 0.0f;
    float _footstepDistance = Config::FOOTSTEP_DISTANCE;
    float _airPeakY = 0.0f;
    float _energy = Config::ENERGY_MAX;
    float _regenDelay = 0.0f;
    float _health = Config::HEALTH_MAX;
    bool _dead = false;
    bool _inCar = false;
};

#endif