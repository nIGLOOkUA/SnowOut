#include "GameScene.h"
#include "Assets.h"
#include "Background.h"
#include "Campfire.h"
#include "CameraController.h"
#include "Config.h"
#include "LevelBuilder.h"
#include "Hangar.h"
#include "HUD.h"
#include "InputController.h"
#include "IceWall.h"
#include <algorithm>
#include "MainMenuScene.h"
#include "Player.h"
#include "Pickup.h"
#include "PlayerAnimations.h"
#include "RoadSection.h"
#include "SnowEffect.h"
#include "SoundManager.h"
#include "Strings.h"
#include "Car.h"
#include "VictoryScene.h"
#include "WeatherStation.h"
USING_NS_CC;

static constexpr const char* RESPAWN_KEY = "respawn";
static constexpr const char* VICTORY_KEY = "victory";

static void pauseSubtree(Node* node, bool paused)
{
    if (paused) node->pause();
    else node->resume();
    for (auto child : node->getChildren()) pauseSubtree(child, paused);
}

Scene* GameScene::createScene(const SaveData& save)
{
    auto scene = new GameScene();
    if (scene->init(save))
    {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

GameScene::~GameScene()
{
    CC_SAFE_RELEASE(_input);
    delete _camera;
    delete _level;
}

bool GameScene::init(const SaveData& save)
{
    if (!Scene::initWithPhysics()) return false;

    getPhysicsWorld()->setGravity(Vec2(0, Config::GRAVITY));

    _world = Node::create();
    addChild(_world);

    _level = new LevelContext();
    _level->world = _world;
    LevelBuilder::build(*_level, save);
    _car = Car::create();
    if (!_car) return false;
    _world->addChild(_car);
    if (_level->hangar) _car->placeAt(_level->hangar->getCarParkPos(), 0);
    else _car->setVisible(false);
    _level->road->onCrash = [this]() { onCarCrashed(); };

    if (save.exists)
    {
        auto campfire = _level->getCheckpoint(save.checkpoint);
        if (!campfire) campfire = _level->getCheckpoint(1);
        if (campfire)
        {
            _activeCheckpoint = campfire->getIndex();
            campfire->activate();
        }
    }
    _camera = new CameraController(getDefaultCamera());
    _camera->setBounds(_level->worldBounds);

    PlayerAnimations::preload();
    _player = Player::create();
    if (!_player) return false;
    _player->respawnAt(checkpointPosition());
    if (save.exists) _player->setGear(save.hasAxe, save.hasCrampons);
    _world->addChild(_player);
    _camera->setTarget(_player);
    _camera->snapTo();

    _background = Background::create();
    addChild(_background, -100);

    _snow = SnowEffect::create();
    addChild(_snow, 50);

    _hud = HUD::create();
    addChild(_hud, Config::HUD_Z);
    _hud->onPause = [this]() { setPaused(true); };
    _hud->onResume = [this]() { setPaused(false); };
    _hud->onRestart = [this]() { onRestartPressed(); };
    _hud->onMainMenu = []() {
        Director::getInstance()->replaceScene(MainMenuScene::createScene());
    };
    _level->onDeathZoneTouched = [this]() { killPlayer(); };
    _level->onCampfireTouched = [this](Campfire* campfire) { onCheckpointTouched(campfire); };
    _level->onPickupTouched = [this](Pickup* pickup) { onPickupTouched(pickup); };
    _player->onLanded = [this](float fallHeight) {
        auto& sound = SoundManager::getInstance();
        sound.playSfx(Assets::SFX_LAND);
        if (fallHeight > Config::SAFE_FALL_HEIGHT)
        {
            sound.playSfx(Assets::SFX_HURT);
            _player->takeDamage((fallHeight - Config::SAFE_FALL_HEIGHT) * Config::FALL_DAMAGE_PER_PX);
        }
    };
    _player->onDied = [this]() {
        SoundManager::getInstance().playSfx(Assets::SFX_DEATH);
        _hud->setHealth(_player->healthRatio());
        _world->scheduleOnce([this](float) { respawn(); }, Config::RESPAWN_DELAY, RESPAWN_KEY);
    };

    _input = new InputController();
    _input->attach(this);

    if (_activeCheckpoint == Config::DRIVING_CHECKPOINT) startDrivingAtRoadStart();
    _hud->updateView(_camera->getViewOrigin());
    updateView(true);
    scheduleUpdate();
    return true;
}

void GameScene::onEnter()
{
    Scene::onEnter();
    auto& sound = SoundManager::getInstance();
    sound.preloadSfx(Assets::SFX_DEATH);
    if (_mode == GameMode::Driving) sound.playMusic(Assets::MUSIC_DRIVE);
    else sound.playMusic(Assets::MUSIC_GAME);
    if (_mode == GameMode::Driving) sound.startEngine();
}

void GameScene::onExit()
{
    SoundManager::getInstance().stopEngine();
    Scene::onExit();
}

void GameScene::update(float dt)
{
    if (_input->wasPressed(Key::Pause))
    {
        if (!_hud->cancelConfirmation() && !_hud->closeHelp()) setPaused(!_paused);
    }
    else if (_input->wasPressed(Key::Help))
    {
        if (!_hud->closeHelp() && !_paused) _hud->openHelp();
    }

    if (!_paused)
    {
        if (_mode == GameMode::OnFoot && !_player->isDead())
        {
            const auto climbWall = _level->findClimbWall(_player->getBodyRect());
            _player->updateMovement(dt, *_input, *getPhysicsWorld(), climbWall);
            if (!_player->isDead()) _level->updateTriggers(_player->getBodyRect(), dt);
            _hud->setHealth(_player->healthRatio());
            _hud->setEnergy(_player->energyRatio());
        }
        if (_mode == GameMode::OnFoot)
        {
            if (!updateHangarInteraction())
            {
                _hud->setPrompt("");
                updateWallInteraction();
            }
        }
        else updateDriving(dt);
        _camera->update(dt);
        updateView(false);
        _hud->updateView(_camera->getViewOrigin());
    }
    _input->endFrame();
}

bool GameScene::updateHangarInteraction()
{
    auto hangar = _level->hangar;
    if (!hangar || _player->isDead() || !hangar->canEnter(_player->getBodyRect())) return false;

    if (_hasFuel) _hud->setPrompt(Str::HINT_ENTER_CAR);
    else _hud->setPrompt(Str::HINT_NEED_FUEL);
    if (!_hasFuel || !_input->wasPressed(Key::Action)) return true;

    _mode = GameMode::EnteringCar;
    _player->setInCar(true);
    _hud->setInCar(true);
    _hud->setPrompt("");
    _car->startDriving(Config::CAR_SPEED, CarState::Cutscene);
    _camera->setTarget(_car);
    SoundManager::getInstance().startEngine();
    return true;
}

void GameScene::updateDriving(float dt)
{
    auto road = _level->road;
    if (_mode == GameMode::EnteringCar)
    {
        _car->update(dt);
        _level->hangar->updateGate(_car->getHitRect());
        if (_car->getPositionX() < road->getStartPos().x) return;

        _activeCheckpoint = Config::DRIVING_CHECKPOINT;
        if (auto campfire = _level->getCheckpoint(_activeCheckpoint)) campfire->activate();
        SoundManager::getInstance().playSfx(Assets::SFX_CHECKPOINT);
        startDrivingAtRoadStart();
        saveProgress(Str::PROGRESS_SAVED);
        return;
    }
    if (_mode != GameMode::Driving || _car->getState() != CarState::Driving) return;

    const int laneChange = static_cast<int>(_input->wasPressed(Key::Up))
                         - static_cast<int>(_input->wasPressed(Key::Down));
    if (laneChange != 0) _car->switchLane(laneChange, road->getLaneY(0), road->getLaneY(1));
    const float drivingTime = std::min(dt, _carFuel / Config::CAR_FUEL_USE_PER_SECOND);
    _carFuel = std::max(0.0f, _carFuel - drivingTime * Config::CAR_FUEL_USE_PER_SECOND);
    const int cans = road->update(drivingTime, _car);
    if (cans > 0)
    {
        _carFuel = std::min(Config::CAR_FUEL_MAX, _carFuel + cans * Config::CAR_FUEL_PER_CAN);
        _hud->showMessage(Str::CAR_REFUELED, Config::HUD_MESSAGE_TIME);
    }
    _hud->setFuel(_carFuel / Config::CAR_FUEL_MAX);
    if (_car->getState() != CarState::Driving) return;
    if (_level->station->finish(_car))
    {
        onVictory();
    }
    else if (_carFuel <= 0.0f)
    {
        _car->crash();
        _hud->showMessage(Str::CAR_OUT_OF_FUEL, Config::HUD_MESSAGE_TIME);
        onCarCrashed();
    }
}

void GameScene::updateWallInteraction()
{
    if (_player->isDead() || !_player->hasAxe() || !_input->wasPressed(Key::Action)) return;

    const auto player = _player->getBodyRect();
    IceWall* nearest = nullptr;
    float closest = Config::INTERACT_DISTANCE * Config::INTERACT_DISTANCE;
    for (auto wall : _level->iceWalls)
    {
        if (wall->isClimbable() || wall->isBroken()) continue;

        const auto bounds = wall->getWorldRect();
        const float dx = std::max({0.0f, bounds.getMinX() - player.getMaxX(),
                                   player.getMinX() - bounds.getMaxX()});
        const float dy = std::max({0.0f, bounds.getMinY() - player.getMaxY(),
                                   player.getMinY() - bounds.getMaxY()});
        const float distance = dx * dx + dy * dy;
        if (distance <= closest)
        {
            closest = distance;
            nearest = wall;
        }
    }

    if (nearest) nearest->breakWall();
}

void GameScene::updateView(bool instant)
{
    Vec2 viewOrigin = _camera->getViewOrigin();
    Vec2 viewCenter = viewOrigin + Vec2(Config::DESIGN_W / 2, Config::DESIGN_H / 2);

    _currentZone = _level->zoneAt(viewCenter);
    _background->setZone(_currentZone, instant);
    _background->updateView(viewOrigin);
    _snow->updateView(viewOrigin);
}

void GameScene::setPaused(bool paused)
{
    if (_paused == paused) return;
    _paused = paused;
    _input->reset();
    auto& sound = SoundManager::getInstance();
    if (paused) sound.stopEngine();
    else if (_car->getState() == CarState::Cutscene || _car->getState() == CarState::Driving)
        sound.startEngine();
    if (paused) getPhysicsWorld()->setSpeed(0.0f);
    else getPhysicsWorld()->setSpeed(1.0f);
    pauseSubtree(_world, paused);
    pauseSubtree(_snow, paused);
    pauseSubtree(_background, paused);
    _hud->setPausedView(paused);
}

Vec2 GameScene::checkpointPosition() const
{
    auto campfire = _level->getCheckpoint(_activeCheckpoint);
    if (campfire && campfire->isActivated()) return campfire->getSpawnPoint();
    return _level->zoneBounds[0].origin + Vec2(Config::PLAYER_START_X, Config::PLAYER_START_Y);
}

void GameScene::killPlayer()
{
    _player->die();
}

void GameScene::respawn()
{
    _level->resetAll();
    if (_activeCheckpoint == Config::DRIVING_CHECKPOINT
        || _mode == GameMode::Driving || _mode == GameMode::Victory)
    {
        startDrivingAtRoadStart();
        return;
    }

    SoundManager::getInstance().stopEngine();
    if (_level->hangar)
    {
        _car->placeAt(_level->hangar->getCarParkPos(), 0);
        _car->setVisible(true);
    }
    else _car->setVisible(false);
    _mode = GameMode::OnFoot;
    _player->respawnAt(checkpointPosition());
    _hud->setInCar(false);
    _hud->setHealth(_player->healthRatio());
    _hud->setEnergy(_player->energyRatio());
    _camera->setTarget(_player);
    _camera->snapTo();
}

void GameScene::onRestartPressed()
{
    setPaused(false);
    _world->unschedule(RESPAWN_KEY);
    _world->unschedule(VICTORY_KEY);
    respawn();
}

void GameScene::onCheckpointTouched(Campfire* campfire)
{
    if (campfire->getIndex() < _activeCheckpoint || campfire->isActivated()) return;

    _activeCheckpoint = campfire->getIndex();
    campfire->activate();
    _player->healFull();
    SoundManager::getInstance().playSfx(Assets::SFX_CHECKPOINT);
    saveProgress(Str::PROGRESS_SAVED);
}

void GameScene::onPickupTouched(Pickup* pickup)
{
    const auto type = pickup->getType();
    pickup->collect();
    SoundManager::getInstance().playSfx(Assets::SFX_PICKUP);
    if (type == PickupType::Fuel)
    {
        _hasFuel = true;
        _hud->showMessage(Str::FOUND_FUEL, Config::HUD_MESSAGE_TIME);
        return;
    }

    if (type == PickupType::Axe)
    {
        _player->giveAxe();
        saveProgress(Str::FOUND_AXE);
    }
    else if (type == PickupType::Crampons)
    {
        _player->giveCrampons();
        saveProgress(Str::FOUND_CRAMPONS);
    }
}

void GameScene::saveProgress(const char* message) const
{
    SaveData save;
    save.exists = true;
    save.checkpoint = _activeCheckpoint;
    save.hasAxe = _player->hasAxe();
    save.hasCrampons = _player->hasCrampons();
    if (SaveSystem::save(save)) _hud->showMessage(message, Config::HUD_MESSAGE_TIME);
    else _hud->showMessage(Str::SAVE_FAILED, Config::HUD_MESSAGE_TIME);
}

void GameScene::startDrivingAtRoadStart()
{
    _world->unschedule(RESPAWN_KEY);
    _world->unschedule(VICTORY_KEY);
    _level->road->resetAll();
    _level->station->reset();
    _player->setInCar(true);
    _car->setVisible(true);
    _car->placeAt(_level->road->getStartPos(), 0);
    _car->startDriving(Config::CAR_SPEED);
    _mode = GameMode::Driving;
    _hud->setInCar(true);
    _carFuel = Config::CAR_FUEL_MAX;
    _hud->setFuel(1.0f);
    _hud->setHealth(1.0f);
    _hud->setPrompt(Str::HINT_DRIVING);
    if (isRunning())
    {
        auto& sound = SoundManager::getInstance();
        sound.playMusic(Assets::MUSIC_DRIVE);
        sound.startEngine();
    }
    _camera->setTarget(_car);
    _camera->snapTo();
}

void GameScene::onCarCrashed()
{
    SoundManager::getInstance().stopEngine();
    _hud->setHealth(0.0f);
    _world->scheduleOnce([this](float) { respawn(); }, Config::RESPAWN_DELAY, RESPAWN_KEY);
}

void GameScene::onVictory()
{
    _mode = GameMode::Victory;
    _hud->setPrompt("");
    auto& sound = SoundManager::getInstance();
    sound.stopEngine();
    sound.stopMusic();
    sound.playSfx(Assets::SFX_WIN);
    SaveSystem::clear();
    _world->scheduleOnce([](float) {
        Director::getInstance()->replaceScene(VictoryScene::create());
    }, Config::VICTORY_DELAY, VICTORY_KEY);
}