#ifndef GAME_SCENE_H
#define GAME_SCENE_H
#include "cocos2d.h"
#include "SaveSystem.h"
USING_NS_CC;

class Background;
class Campfire;
class CameraController;
class HUD;
class InputController;
class LevelContext;
class Player;
class Pickup;
class SnowEffect;
class Car;

class GameScene : public Scene
{
public:
    static Scene* createScene(const SaveData& save);
    virtual ~GameScene();
    bool init(const SaveData& save);
    void onEnter() override;
    void onExit() override;
    virtual void update(float dt) override;
private:
    enum class GameMode { OnFoot, EnteringCar, Driving, Victory };
    void updateView(bool instant);
    void updateWallInteraction();
    bool updateHangarInteraction();
    void updateDriving(float dt);
    void setPaused(bool paused);
    Vec2 checkpointPosition() const;
    void killPlayer();
    void respawn();
    void onRestartPressed();
    void onCheckpointTouched(Campfire* campfire);
    void onPickupTouched(Pickup* pickup);
    void saveProgress(const char* message) const;
    void startDrivingAtRoadStart();
    void onCarCrashed();
    void onVictory();
    Node* _world = nullptr;
    LevelContext* _level = nullptr;
    CameraController* _camera = nullptr;
    Background* _background = nullptr;
    SnowEffect* _snow = nullptr;
    HUD* _hud = nullptr;
    InputController* _input = nullptr;
    Player* _player = nullptr;
    Car* _car = nullptr;
    GameMode _mode = GameMode::OnFoot;
    bool _paused = false;
    bool _hasFuel = false;
    float _carFuel = 0.0f;
    int _activeCheckpoint = 1;
    int _currentZone = 0;
};

#endif