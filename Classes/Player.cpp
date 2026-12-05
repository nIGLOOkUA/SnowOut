#include "Player.h"
#include "SoundManager.h"
#include "Assets.h"
#include "InputController.h"
#include "IceWall.h"
#include <algorithm>
#include <cmath>
#include "PlayerAnimations.h"
USING_NS_CC;

bool Player::init()
{
    if (!Node::init()) return false;

    const Size bodySize(Config::PLAYER_BODY_W, Config::PLAYER_BODY_H);
    auto body = PhysicsBody::createBox(bodySize, PhysicsMaterial(1, 0, 0),
                                      Vec2(0, bodySize.height / 2));
    body->setRotationEnable(false);
    body->setCategoryBitmask(CAT_PLAYER);
    body->setCollisionBitmask(CAT_GROUND | CAT_ICE | CAT_WALL);
    setPhysicsBody(body);

    if (auto frame = PlayerAnimations::frame(Assets::PLAYER_SET_BASE, "idle"))
    {
        _sprite = Sprite::createWithSpriteFrame(frame);
        _sprite->setAnchorPoint(Vec2::ANCHOR_MIDDLE_BOTTOM);
        _sprite->setScale(Config::PLAYER_SCALE);
        _sprite->setPositionY(-Config::PLAYER_SPRITE_BOTTOM_PADDING * Config::PLAYER_SCALE);
        addChild(_sprite);
    }
    else
    {
        auto placeholder = DrawNode::create();
        placeholder->drawSolidRect(Vec2(-bodySize.width / 2, 0),
                                   Vec2(bodySize.width / 2, bodySize.height),
                                   Color4F::WHITE);
        addChild(placeholder);
    }

    return true;
}

void Player::updateMovement(float dt, const InputController& input, PhysicsWorld& world,
                            const IceWall* climbWall)
{
    if (_dead || _inCar) return;

    const int direction = static_cast<int>(input.isDown(Key::Right))
                        - static_cast<int>(input.isDown(Key::Left));
    const bool climbing = updateClimb(dt, input, direction, climbWall);
    bool hasRunEnergy = _energy >= Config::ENERGY_MIN_TO_RUN;
    if (_running) hasRunEnergy = _energy > 0.0f;
    _running = !climbing && direction != 0 && input.isDown(Key::Run) && hasRunEnergy;

    if (_running)
    {
        _energy = std::max(0.0f, _energy - Config::ENERGY_DRAIN * dt);
        _regenDelay = Config::ENERGY_REGEN_DELAY;
        _running = _energy > 0.0f;
    }
    else
    {
        const float waiting = std::min(dt, _regenDelay);
        _regenDelay -= waiting;
        _energy = std::min(Config::ENERGY_MAX, _energy + Config::ENERGY_REGEN * (dt - waiting));
    }

    if (climbing)
    {
        _footstepDistance = Config::FOOTSTEP_DISTANCE;
        return;
    }

    auto body = getPhysicsBody();
    auto velocity = body->getVelocity();
    int support = 0;
    if (std::abs(velocity.y) <= Config::GROUNDED_VERTICAL_SPEED)
        support = groundCategory(world);
    float targetSpeed = direction * Config::WALK_SPEED;
    if (_running) targetSpeed = direction * Config::RUN_SPEED;
    if (support == CAT_ICE && !_hasCrampons)
    {
        float step = Config::ICE_ACCEL * dt;
        if (direction == 0) step = Config::ICE_DECEL * dt;
        velocity.x += clampf(targetSpeed - velocity.x, -step, step);
    }
    else
    {
        velocity.x = targetSpeed;
    }
    if (direction != 0 || velocity.y <= 0.0f) _climbExitSpeed = 0.0f;
    if (_climbExitSpeed != 0.0f) velocity.x = _climbExitSpeed;
    velocity.x = limitSpeedByWalls(velocity.x, dt, world);
    Movement groundMovement = Movement::Idle;
    if (_running) groundMovement = Movement::Run;
    else if (direction != 0) groundMovement = Movement::Walk;
    const bool jumpRequested = input.isDown(Key::Up) || input.wasPressed(Key::Up);
    const auto movement = updateVerticalMovement(dt, jumpRequested, support != 0,
                                                 velocity, groundMovement);
    if (_dead) return;
    body->setVelocity(velocity);

    if ((movement == Movement::Walk || movement == Movement::Run) && velocity.x != 0)
    {
        _footstepDistance += std::abs(velocity.x) * dt;
        if (_footstepDistance >= Config::FOOTSTEP_DISTANCE)
        {
            SoundManager::getInstance().playSfx(Assets::SFX_FOOTSTEP);
            _footstepDistance = std::fmod(_footstepDistance, Config::FOOTSTEP_DISTANCE);
        }
    }
    else _footstepDistance = Config::FOOTSTEP_DISTANCE;

    if (_sprite && direction != 0) _sprite->setFlippedX(direction < 0);
    setMovementAnimation(movement);
}

bool Player::updateClimb(float dt, const InputController& input, int direction,
                         const IceWall* nearbyWall)
{
    const bool up = input.isDown(Key::Up);
    if (!up) _climbNeedsRelease = false;

    auto body = getPhysicsBody();
    if (!_climbWall)
    {
        if (!_hasCrampons || !nearbyWall || !up || direction != 0 || _climbNeedsRelease
            || _climbExitSpeed != 0.0f)
            return false;
        _climbWall = nearbyWall;
        _grounded = false;
        _running = false;
        body->setGravityEnable(false);
    }

    const int vertical = static_cast<int>(up) - static_cast<int>(input.isDown(Key::Down));
    const float y = getPositionY();
    const bool atTop = vertical > 0 && y >= _climbWall->getTopY() - Config::CLIMB_TOP_MARGIN;
    const float bottom = _climbWall->getPositionY();
    if (direction != 0 || atTop || (vertical < 0 && y <= bottom))
    {
        const int exitDir = _climbWall->getExitDir();
        stopClimbing();
        _climbNeedsRelease = up;
        if (atTop && direction == 0)
        {
            _climbExitSpeed = exitDir * Config::CLIMB_TOP_PUSH_X;
            body->setVelocity(Vec2(0, Config::CLIMB_TOP_PUSH_Y));
            if (_sprite) _sprite->setFlippedX(exitDir < 0);
            setMovementAnimation(Movement::Airborne);
            return true;
        }
        body->setVelocity(Vec2(direction * Config::CLIMB_TOP_PUSH_X, 0));
        setMovementAnimation(Movement::Falling);
        return true;
    }

    float speed = vertical * Config::CLIMB_SPEED;
    if (speed < 0.0f && dt > 0.0f)
        speed = std::max(speed, (bottom - y) / dt);
    body->setVelocity(Vec2(0, speed));
    setMovementAnimation(Movement::Climb);
    if (_sprite)
    {
        float angle = 0.0f;
        if (speed != 0.0f)
            angle = std::sin(y * Config::CLIMB_SWAY_PER_PX) * Config::CLIMB_SWAY_ANGLE;
        _sprite->setRotation(angle);
    }
    return true;
}

void Player::stopClimbing()
{
    _climbWall = nullptr;
    _climbNeedsRelease = false;
    _climbExitSpeed = 0.0f;
    _airPeakY = getPositionY();
    getPhysicsBody()->setGravityEnable(true);
}

float Player::limitSpeedByWalls(float speed, float dt, PhysicsWorld& world) const
{
    if (speed == 0 || dt <= 0) return speed;

    float direction = 1.0f;
    if (speed < 0.0f) direction = -1.0f;
    const float reach = std::abs(speed) * dt + Config::WALL_GAP;
    const auto feet = getPosition();
    const float edge = Config::PLAYER_BODY_W / 2;
    float closest = reach;

    const float probeHeights[] = {
        Config::WALL_PROBE_MARGIN, Config::PLAYER_BODY_H / 2,
        Config::PLAYER_BODY_H - Config::WALL_PROBE_MARGIN
    };
    for (const float height : probeHeights)
    {
        world.rayCast([&](PhysicsWorld&, const PhysicsRayCastInfo& hit, void*) {
            const int surface = hit.shape->getCategoryBitmask() & (CAT_GROUND | CAT_ICE | CAT_WALL);
            if (surface) closest = std::min(closest, hit.fraction * reach);
            return true;
        }, feet + Vec2(direction * edge, height), feet + Vec2(direction * (edge + reach), height), nullptr);
    }

    if (closest >= reach) return speed;
    // Limit this frame's movement to the distance before the nearest wall.
    return direction * std::max(0.0f, closest - Config::WALL_GAP) / dt;
}

int Player::groundCategory(PhysicsWorld& world) const
{
    const auto feet = getPosition();
    const auto halfWidth = Config::PLAYER_BODY_W / 2;
    int support = 0;
    for (const float offset : {-halfWidth, halfWidth})
    {
        float closest = 1.0f;
        int category = 0;
        world.rayCast([&](PhysicsWorld&, const PhysicsRayCastInfo& hit, void*) {
            const int surface = hit.shape->getCategoryBitmask() & (CAT_GROUND | CAT_ICE | CAT_WALL);
            if (hit.normal.y > 0.0f && surface && hit.fraction <= closest)
            {
                closest = hit.fraction;
                category = surface;
            }
            return true;
        }, feet + Vec2(offset, Config::GROUND_PROBE_START),
           feet + Vec2(offset, -Config::GROUND_PROBE_DEPTH), nullptr);
        support |= category;
    }
    return support;
}

Player::Movement Player::updateVerticalMovement(float dt, bool jumpRequested, bool hasSupport,
                                                Vec2& velocity, Movement groundMovement)
{
    const bool wasGrounded = _grounded;
    _grounded = hasSupport;
    _poseTime = std::max(0.0f, _poseTime - dt);

    if (_grounded)
    {
        const float landingY = getPositionY();
        if (!wasGrounded && onLanded)
        {
            onLanded(_airPeakY - landingY);
            if (_dead) return Movement::Idle;
        }
        _airPeakY = landingY;

        if (jumpRequested)
        {
            SoundManager::getInstance().playSfx(Assets::SFX_JUMP);
            _grounded = false;
            velocity.y = Config::JUMP_SPEED;
            _poseTime = Config::JUMP_START_TIME;
            return Movement::JumpStart;
        }

        if (!wasGrounded)
            _poseTime = Config::LAND_TIME;
        if (_poseTime > 0.0f) return Movement::Land;
        return groundMovement;
    }

    _airPeakY = std::max(_airPeakY, getPositionY());
    if (_movement == Movement::JumpStart && _poseTime > 0.0f) return Movement::JumpStart;
    if (_movement == Movement::JumpStart || _movement == Movement::Airborne) return Movement::Airborne;
    return Movement::Falling;
}

float Player::energyRatio() const
{
    return _energy / Config::ENERGY_MAX;
}

void Player::setGear(bool axe, bool crampons)
{
    if (_hasAxe == axe && _hasCrampons == crampons) return;
    _hasAxe = axe;
    _hasCrampons = crampons;
    setMovementAnimation(_movement, true);
}

void Player::giveAxe()
{
    setGear(true, _hasCrampons);
}

void Player::giveCrampons()
{
    setGear(_hasAxe, true);
}

const char* Player::gearSet() const
{
    if (_hasAxe && _hasCrampons) return Assets::PLAYER_SET_FULL;
    if (_hasAxe) return Assets::PLAYER_SET_AXE;
    if (_hasCrampons) return Assets::PLAYER_SET_CRAMPONS;
    return Assets::PLAYER_SET_BASE;
}

void Player::setMovementAnimation(Movement movement, bool refresh)
{
    if (!refresh && _movement == movement) return;
    _movement = movement;
    if (!_sprite) return;
    _sprite->stopAllActions();
    _sprite->setRotation(0.0f);
    const char* set = gearSet();

    if (movement == Movement::Walk || movement == Movement::Run)
    {
        const char* name = "walk";
        if (movement == Movement::Run) name = "run";
        auto animation = PlayerAnimations::get(set, name);
        if (!animation && (_hasAxe || _hasCrampons))
            animation = PlayerAnimations::get(Assets::PLAYER_SET_BASE, name);
        if (animation)
        {
            _sprite->runAction(RepeatForever::create(Animate::create(animation)));
            return;
        }
    }

    const char* pose = "idle";
    switch (movement)
    {
    case Movement::JumpStart: pose = "jump_1"; break;
    case Movement::Airborne:
    case Movement::Falling: pose = "jump_2"; break;
    case Movement::Land: pose = "jump_3"; break;
    case Movement::Climb: pose = "climb"; break;
    default: break;
    }

    auto frame = PlayerAnimations::frame(set, pose);
    if (!frame && (_hasAxe || _hasCrampons))
        frame = PlayerAnimations::frame(Assets::PLAYER_SET_BASE, pose);
    if (!frame && movement != Movement::Idle)
        frame = PlayerAnimations::frame(Assets::PLAYER_SET_BASE, "idle");
    if (frame) _sprite->setSpriteFrame(frame);
}

Rect Player::getBodyRect() const
{
    const auto position = getPosition();
    return Rect(position.x - Config::PLAYER_BODY_W / 2, position.y,
                Config::PLAYER_BODY_W, Config::PLAYER_BODY_H);
}

void Player::die()
{
    if (_dead || _inCar) return;

    stopClimbing();
    _dead = true;
    _health = 0.0f;
    getPhysicsBody()->setVelocity(Vec2::ZERO);
    getPhysicsBody()->setEnabled(false);
    setVisible(false);
    setMovementAnimation(Movement::Idle);
    if (onDied) onDied();
}

void Player::takeDamage(float amount)
{
    if (_dead || _inCar || !(amount > 0.0f)) return;

    _health = std::max(0.0f, _health - amount);
    if (_health == 0.0f) die();
}

void Player::healFull()
{
    if (!_dead) _health = Config::HEALTH_MAX;
}

void Player::respawnAt(Vec2 position)
{
    auto body = getPhysicsBody();
    body->setVelocity(Vec2::ZERO);
    body->resetForces();
    stopClimbing();
    setPosition(position);
    _grounded = false;
    _running = false;
    _poseTime = 0.0f;
    _airPeakY = position.y;
    _regenDelay = 0.0f;
    _energy = Config::ENERGY_MAX;
    _dead = false;
    healFull();
    setMovementAnimation(Movement::Idle, true);
    setInCar(false);
}

void Player::setInCar(bool inCar)
{
    if (inCar) stopClimbing();
    _inCar = inCar;
    _footstepDistance = Config::FOOTSTEP_DISTANCE;
    getPhysicsBody()->setVelocity(Vec2::ZERO);
    getPhysicsBody()->setEnabled(!inCar && !_dead);
    setVisible(!inCar && !_dead);
}