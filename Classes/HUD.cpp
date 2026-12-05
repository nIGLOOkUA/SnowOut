#include "HUD.h"
#include "Assets.h"
#include "Config.h"
#include "SoundManager.h"
#include "Strings.h"
#include "ui/UIScale9Sprite.h"
USING_NS_CC;

namespace
{
std::string resolveAsset(const char* path)
{
    auto files = FileUtils::getInstance();
    const bool notify = files->isPopupNotify();
    files->setPopupNotify(false);
    const auto resolvedPath = files->fullPathForFilename(path);
    files->setPopupNotify(notify);
    return resolvedPath;
}

Texture2D* loadTexture(const char* path)
{
    const auto resolvedPath = resolveAsset(path);
    if (!resolvedPath.empty())
        if (auto texture = Director::getInstance()->getTextureCache()->addImage(resolvedPath)) return texture;
    return nullptr;
}

Sprite* loadSprite(const char* path)
{
    auto texture = loadTexture(path);
    if (!texture) return nullptr;
    return Sprite::createWithTexture(texture);
}

Sprite* loadBarIcon(const char* path)
{
    auto icon = loadSprite(path);
    if (icon)
    {
        const auto& size = icon->getContentSize();
        icon->setScale(Config::HUD_ICON_SIZE / std::max(size.width, size.height));
    }
    return icon;
}

Node* makeEnergyIcon(const Color3B& color)
{
    if (auto sprite = loadBarIcon(Assets::UI_ENERGY)) return sprite;
    auto bolt = DrawNode::create();
    const float s = Config::HUD_ICON_SIZE;
    bolt->drawTriangle(Vec2(-0.30f, -0.06f) * s, Vec2(0.12f, 0.45f) * s,
                       Vec2(0.02f, -0.06f) * s, Color4F(color));
    bolt->drawTriangle(Vec2(-0.02f, 0.06f) * s, Vec2(0.30f, 0.06f) * s,
                       Vec2(-0.12f, -0.45f) * s, Color4F(color));
    return bolt;
}

Label* makeLabel(const std::string& text, float size)
{
    const auto path = resolveAsset(Assets::FONT);
    if (!path.empty())
        if (auto label = Label::createWithTTF(text, path, size)) return label;
    return Label::createWithSystemFont(text, "Arial", size);
}
}

bool HUD::init()
{
    if (!Layer::init()) return false;
    const float halfIcon = Config::HUD_ICON_SIZE / 2;
    const float top = Config::DESIGN_H - Config::HUD_MARGIN - halfIcon;
    const float spacing = Config::HUD_ICON_SIZE + Config::HUD_GAP;
    _healthBar = addBar(this, top, loadBarIcon(Assets::UI_HEALTH), Color3B(225, 82, 78));
    _energyRow = Node::create();
    addChild(_energyRow);
    const Color3B energyColor(87, 183, 221);
    _energyBar = addBar(_energyRow, top - spacing, makeEnergyIcon(energyColor), energyColor);
    _fuelRow = Node::create();
    addChild(_fuelRow);
    _fuelBar = addBar(_fuelRow, top - spacing, loadBarIcon(Assets::UI_FUEL), Color3B(233, 173, 64));
    setInCar(false);

    _hint = makeLabel("", Config::HUD_HINT_FONT);
    _hint->setPosition(Config::DESIGN_W / 2, Config::HUD_MARGIN + halfIcon);
    _hint->enableOutline(Color4B::BLACK, 2);
    _hint->setOpacity(0);
    addChild(_hint);

    _gameControls = Node::create();
    addChild(_gameControls);
    const Vec2 corner(Config::HUD_MARGIN + halfIcon, top);
    addButton(_gameControls, Assets::UI_BUTTON_PAUSE, Str::PAUSE_SYMBOL, corner)
        ->addClickEventListener([this](Ref*) { if (onPause) onPause(); });
    addButton(_gameControls, Assets::UI_BUTTON_RESTART, Str::RESTART_SYMBOL, corner - Vec2(0, spacing))
        ->addClickEventListener([this](Ref*) { showConfirmation(Confirmation::Restart); });

    const Vec2 center(Config::DESIGN_W / 2, Config::DESIGN_H / 2);
    const Vec2 buttonStep(Config::HUD_MENU_BUTTON_W + Config::HUD_GAP, 0);
    const Vec2 headingOffset(0, Config::HUD_MENU_BUTTON_H);
    const Color4B shade(0, 0, 0, 155);
    _pauseOverlay = LayerColor::create(shade, Config::DESIGN_W, Config::DESIGN_H);
    addChild(_pauseOverlay, 1);
    auto title = makeLabel(Str::PAUSE, Config::HUD_PAUSE_FONT);
    title->setPosition(center + headingOffset);
    _pauseOverlay->addChild(title);
    addButton(_pauseOverlay, Assets::UI_BUTTON_RESUME, Str::RESUME_SYMBOL,
              center - buttonStep, Assets::UI_BUTTON_RESUME_SELECTED)
        ->addClickEventListener([this](Ref*) { if (onResume) onResume(); });
    addButton(_pauseOverlay, Assets::UI_BUTTON_RESTART, Str::RESTART_SYMBOL,
              center, Assets::UI_BUTTON_RESTART_SELECTED)
        ->addClickEventListener([this](Ref*) { showConfirmation(Confirmation::Restart); });
    addButton(_pauseOverlay, Assets::UI_BUTTON_MENU, Str::MENU_SYMBOL,
              center + buttonStep, Assets::UI_BUTTON_MENU_SELECTED)
        ->addClickEventListener([this](Ref*) { showConfirmation(Confirmation::MainMenu); });

    _confirmationOverlay = LayerColor::create(shade, Config::DESIGN_W, Config::DESIGN_H);
    addChild(_confirmationOverlay, 2);
    auto warning = makeLabel(Str::LOST_PROGRESS, Config::HUD_HINT_FONT);
    warning->setPosition(center + headingOffset);
    _confirmationOverlay->addChild(warning);
    addButton(_confirmationOverlay, Assets::UI_BUTTON_CONFIRM, Str::CONFIRM_SYMBOL,
              center - buttonStep / 2, Assets::UI_BUTTON_CONFIRM_SELECTED)
        ->addClickEventListener([this](Ref*) { confirmAction(); });
    addButton(_confirmationOverlay, Assets::UI_BUTTON_CANCEL, Str::CANCEL_SYMBOL,
              center + buttonStep / 2, Assets::UI_BUTTON_CANCEL_SELECTED)
        ->addClickEventListener([this](Ref*) { cancelConfirmation(); });

    _helpOverlay = LayerColor::create(shade, Config::DESIGN_W, Config::DESIGN_H);
    auto help = makeLabel(Str::HELP_CONTROLS, Config::HUD_HINT_FONT);
    help->setAlignment(TextHAlignment::CENTER);
    help->setPosition(center);
    help->enableOutline(Color4B::BLACK, 2);
    _helpOverlay->addChild(help);
    _helpOverlay->setVisible(false);
    addChild(_helpOverlay, 1);

    setPausedView(false);
    return true;
}

ProgressTimer* HUD::addBar(Node* parent, float y, Node* icon, const Color3B& color)
{
    const float iconLeft = Config::HUD_MARGIN + Config::HUD_ICON_SIZE + Config::HUD_GAP;
    const float left = iconLeft + Config::HUD_ICON_SIZE + Config::HUD_GAP;
    const Vec2 iconCenter(iconLeft + Config::HUD_ICON_SIZE / 2, y);
    const Vec2 center(left + Config::HUD_BAR_W / 2, y);
    if (icon)
    {
        icon->setPosition(iconCenter);
        parent->addChild(icon);
    }
    else
    {
        auto marker = DrawNode::create();
        marker->drawDot(iconCenter, Config::HUD_ICON_SIZE / 2, Color4F(color));
        parent->addChild(marker);
    }

    if (auto bg = loadSprite(Assets::UI_BAR_BG))
    {
        bg->setPosition(center);
        parent->addChild(bg);
    }
    else
    {
        auto bgLayer = LayerColor::create(Color4B(35, 39, 45, 255), Config::HUD_BAR_W, Config::HUD_BAR_H);
        bgLayer->setPosition(left, y - Config::HUD_BAR_H / 2);
        parent->addChild(bgLayer);
    }
    auto fill = loadSprite(Assets::UI_BAR_FILL);
    if (!fill)
    {
        fill = Sprite::create();
        fill->setTextureRect(Rect(0, 0, Config::HUD_FILL_W, Config::HUD_FILL_H));
    }
    fill->setColor(color);
    auto bar = ProgressTimer::create(fill);
    bar->setType(ProgressTimer::Type::BAR);
    bar->setMidpoint(Vec2(0, 0.5f));
    bar->setBarChangeRate(Vec2(1, 0));
    bar->setPosition(center);
    bar->setPercentage(100);
    parent->addChild(bar);
    return bar;
}

static void addHoverEffect(ui::Button* button, const char* path, const char* hoverPath)
{
    if (!hoverPath || !loadTexture(hoverPath)) return;

    auto mouse = EventListenerMouse::create();
    mouse->onMouseMove = [button, path, hoverPath, hovering = false](EventMouse* event) mutable {
        const Vec2 cursor(event->getCursorX(), event->getCursorY());
        const bool inside = button->hitTest(cursor, Camera::getVisitingCamera(), nullptr);
        if (inside == hovering) return;
        hovering = inside;
        if (hovering) button->loadTextureNormal(hoverPath);
        else button->loadTextureNormal(path);
        button->getRendererNormal()->setStretchEnabled(true);
    };
    button->getEventDispatcher()->addEventListenerWithSceneGraphPriority(mouse, button);
}

ui::Button* HUD::addButton(Node* parent, const char* path, const char* symbol,
                           Vec2 center, const char* hoverPath)
{
    auto button = ui::Button::create();
    button->addTouchEventListener([](Ref*, ui::Widget::TouchEventType event) {
        if (event == ui::Widget::TouchEventType::ENDED)
            SoundManager::getInstance().playSfx(Assets::SFX_BUTTON);
    });
    button->ignoreContentAdaptWithSize(false);
    float iconSize = Config::HUD_ICON_SIZE;
    if (hoverPath) iconSize = Config::HUD_MENU_ICON_SIZE;
    if (loadTexture(path))
    {
        button->loadTextureNormal(path);
        button->getRendererNormal()->setStretchEnabled(true);
        addHoverEffect(button, path, hoverPath);
    }
    else
    {
        auto background = LayerColor::create(Color4B(35, 39, 45, 245), iconSize, iconSize);
        button->getRendererNormal()->addChild(background);
        button->setTitleLabel(makeLabel(symbol, iconSize / 2));
    }
    button->setContentSize(Size(iconSize, iconSize));
    button->setPosition(center);
    parent->addChild(button);
    return button;
}

void HUD::setHealth(float ratio)
{
    _healthBar->setPercentage(clampf(ratio, 0, 1) * 100);
}

void HUD::setEnergy(float ratio)
{
    _energyBar->setPercentage(clampf(ratio, 0, 1) * 100);
}

void HUD::setFuel(float ratio)
{
    _fuelBar->setPercentage(clampf(ratio, 0, 1) * 100);
}

void HUD::setInCar(bool inCar)
{
    _energyRow->setVisible(!inCar);
    _fuelRow->setVisible(inCar);
}

void HUD::updateView(Vec2 viewOrigin)
{
    setPosition(viewOrigin);
}

void HUD::setPausedView(bool paused)
{
    const bool confirming = _confirmation != Confirmation::None;
    const bool showingHelp = _helpOverlay->isVisible();
    _gameControls->setVisible(!paused && !confirming && !showingHelp);
    _pauseOverlay->setVisible(paused && !confirming && !showingHelp);
    _confirmationOverlay->setVisible(confirming);
    if (paused) _hint->pause();
    else _hint->resume();
}

void HUD::showConfirmation(Confirmation action)
{
    if (_confirmation != Confirmation::None) return;
    _restorePause = _pauseOverlay->isVisible();
    _confirmation = action;
    if (onPause) onPause();
    setPausedView(true);
}

bool HUD::cancelConfirmation()
{
    if (_confirmation == Confirmation::None) return false;
    _confirmation = Confirmation::None;
    if (!_restorePause && onResume) onResume();
    setPausedView(_restorePause);
    return true;
}

void HUD::openHelp()
{
    _helpOverlay->setVisible(true);
    if (onPause) onPause();
}

bool HUD::closeHelp()
{
    if (!_helpOverlay->isVisible()) return false;
    _helpOverlay->setVisible(false);
    if (onResume) onResume();
    return true;
}

void HUD::confirmAction()
{
    const auto action = _confirmation;
    _confirmation = Confirmation::None;
    if (action == Confirmation::Restart && onRestart) onRestart();
    if (action == Confirmation::MainMenu && onMainMenu) onMainMenu();
}

void HUD::setPrompt(const std::string& text)
{
    if (_prompt == text) return;
    _prompt = text;
    if (_showingMessage) return;
    _hint->stopAllActions();
    if (!text.empty()) _hint->setString(text);
    int opacity = 255;
    if (text.empty()) opacity = 0;
    _hint->runAction(FadeTo::create(Config::HUD_FADE_TIME, opacity));
}

void HUD::showMessage(const std::string& text, float seconds)
{
    if (text.empty()) return;
    _showingMessage = true;
    _hint->stopAllActions();
    _hint->setString(text);
    _hint->setOpacity(0);
    _hint->runAction(Sequence::create(
        FadeIn::create(Config::HUD_FADE_TIME),
        DelayTime::create(std::max(0.0f, seconds)),
        FadeOut::create(Config::HUD_FADE_TIME),
        CallFunc::create([this]() {
            _showingMessage = false;
            _hint->setString(_prompt);
            if (!_prompt.empty()) _hint->runAction(FadeIn::create(Config::HUD_FADE_TIME));
        }), nullptr));
}