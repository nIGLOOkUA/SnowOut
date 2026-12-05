# SnowOut — план розробки

Документ для виконання (людьми або AI). Рушій **Cocos2d-x 3.17.2**, мова **C++**, платформа **Windows (PC)**, офіційна збірка — `proj.win32/SnowOut.sln` (Debug/Win32, toolset `v145`).
Команда: 3 людини, без окремих ролей. Здача: **6 грудня, 23:59**.

Головне правило: **після кожного завдання гра збирається без помилок і запускається.**

---

## 0. Правила для виконавця (обов'язково прочитати перед будь-яким завданням)

1. Використовувати тільки API Cocos2d-x **3.17.2** (не 4.x). Нічого не змінювати в папці `cocos2d/`.
2. Кожен новий `.cpp` / `.h` кладеться в `Classes/` і **реєструється** в `proj.win32/SnowOut.vcxproj` (`<ClCompile Include="..\Classes\X.cpp" />`, `<ClInclude Include="..\Classes\X.h" />`) та в `proj.win32/SnowOut.vcxproj.filters`. Без цього файл не збереться.
3. `CMakeLists.txt`, `proj.android`, `proj.ios_mac`, `proj.linux` не підтримуються — їх не чіпати.
4. Усі файли — UTF-8. Увесь текст у грі — **українською**, шрифт `fonts/arial.ttf` (у `Marker Felt.ttf` немає кирилиці). Тексти тримати в `Classes/Strings.h`, а не розкидати по коду.
5. Шляхи до ассетів — тільки через константи в `Classes/Assets.h`. Шлях відносно `Resources/`, наприклад `"res/Player/base/player_idle.png"`.
6. Числа для балансу (швидкості, шкода, шанси) — тільки в `Classes/Config.h`.
7. `GameScene` має лишатися «тонким»: кожна механіка живе у своєму класі, а `GameScene` її створює і викликає `update()`. Так менше конфліктів у git.
8. Ассету, якого ще немає, код не повинен падати: ставити заглушку (`DrawNode` / `LayerColor` / наявний спрайт з іншим відтінком).
9. Нові об'єкти рівня додаються **в коді** у файлах зон `Classes/ZoneN.cpp` (без Tiled, без JSON).
10. Після завдання: зібрати Debug/Win32, запустити (F5) і пройти пункт «Перевірка». Тільки після цього комітити.

---

## 1. Опис гри

### 1.1 Сюжет
Удень у горах, під час снігопаду, раптова лавина накриває табір альпініста. Він виживає на дні глибокого каньйону, відрізаний від команди; рація і GPS розбиті. Щоб покликати допомогу, треба дістатися старої метеостанції на гребені хребта. Дорогою він проходить завали, крижані тріщини й покинуті тунелі, знаходить у тунелях льодоруб і кішки. Біля перевалу він знаходить ангар із важким снігоходом з льодовим відвалом, заправляє його, вибиває ворота ангара й мчить гірською дорогою, оминаючи перешкоди, до метеостанції. Там він виходить із машини, і на екрані з'являється напис «ВИ ВИЖИЛИ!».

Вступного ролика немає. Сюжет передається через фон, об'єкти й короткі підказки на екрані.

### 1.2 Структура світу
- Одна **довга безперервна мапа** з 4 зон. Камера слідкує за гравцем **по обох осях** (рух і вправо, і вгору).
- На початку **кожної** зони одне багаття, яке є **чекпойнтом**.
- Фон (небо + гори) змінюється залежно від зони, в якій перебуває гравець.
- Вибору рівнів немає. Між зонами немає окремих екранів.
- Скрізь падає сніг (частинки), освітлення денне.

| Зона | Фон | Що відбувається | Ключові об'єкти |
|---|---|---|---|
| 1 | `Scene_1` | Дно каньйону, розбитий табір. Навчання руху. Тунель з **льодорубом**. Шлях далі перекриває крижана стіна, яку треба розбити. | `tent_wreck`, `campfire`, `platform_rock`, `platform_ice`, `ice_wall` (розбивна), `item_axe` |
| 2 | `Scene_2` | Крижані тріщини: мости, що обвалюються, бурульки, шипи. Тунель з **кішками**. Далі шлях іде вгору крижаними стінами, по яких треба лізти. | `bridge_plank`, `icicle`, шипи (нова текстура), `ice_wall` (для лазіння), `item_crampons` |
| 3 | `Scene_3` | Перевал. Підйом до ангара. Біля машини стоїть каністра пального. Гравець сідає в машину (E), машина вибиває ворота. | `hangar_building`, `hangar_gate`, `item_fuel`, машина |
| 4 | `Scene_4` | Гірська дорога на 2 смуги. Машина їде сама, гравець перемикає смуги, щоб оминати перешкоди. В кінці метеостанція. | `platform_rock` (дорога), `ice_wall` і `tree` (перешкоди), `weather_station` |

### 1.3 Персонаж (пішки)
- **Ходьба:** A / D.
- **Біг:** Shift + A/D. Біг витрачає **енергію**. Енергія відновлюється сама, коли гравець не біжить. При нульовій енергії біг неможливий, персонаж іде кроком.
- **Стрибок:** W (тільки коли стоїть на землі). Якщо тримати W, стрибок повторюється після кожного приземлення. Подвійного стрибка немає.
- **S** пішки нічого не робить.
- **E:** дія (розбити крижану стіну, якщо є льодоруб; сісти в машину).
- **Esc:** пауза / продовжити.
- **Здоров'я:** зменшується від падіння з великої висоти. Здоров'я на нулі → смерть → респавн на останньому багатті.
- **Ковзання:** на `platform_ice` без кішок персонаж ковзає (інерція, повільно розганяється й гальмує), але ходити може. З кішками лід поводиться як камінь.

### 1.4 Спорядження
Знаходиться в тунелях і **підбирається автоматично** дотиком. Підібране спорядження **лишається назавжди**, навіть після смерті, і зберігається у збереження. Гравець може пройти повз тунель, але далі без предмета не пройде. Тоді він натискає «Перезапустити» і повертається до багаття.

| Предмет | Де | Що дає | Набір спрайтів гравця |
|---|---|---|---|
| Льодоруб `item_axe` | Тунель у зоні 1 | Розбивати **розбивні** `ice_wall` клавішею E | `base` → `axe` |
| Кішки `item_crampons` | Тунель у зоні 2 | Не ковзати на `platform_ice`; **лазити** по `ice_wall` для лазіння (W вгору, S вниз, A/D злізти) | `axe` → `full` |
| Каністра `item_fuel` | Біля машини в ангарі (зона 3) | Дає змогу сісти в машину | — |

Набір спрайтів обирається за прапорцями: немає нічого → `base`, тільки льодоруб → `axe`, тільки кішки → `crampons`, обидва → `full`. Оскільки льодоруб завжди перший, набір `crampons` у звичайній грі не з'являється, але код має його підтримувати.

`ice_wall` використовується для двох **різних типів** об'єктів з однією текстурою: «розбивна стіна» (тверда, перекриває шлях) і «стіна для лазіння» (не тверда, по ній лізуть). Стіна для лазіння має темніший відтінок.

### 1.5 Небезпеки (пішки)
| Небезпека | Поведінка | Наслідок |
|---|---|---|
| Прірва | Падіння нижче рівня зони (зона смерті) | Миттєва смерть → респавн |
| Падіння з висоти | Висота падіння понад безпечну | Шкода здоров'ю, пропорційна висоті |
| Бурулька | Коли гравець заходить у зону під нею, вона тремтить (попередження ~0.7 с), потім падає. Гравець встигає відскочити. | Влучила — смерть |
| Шипи | Стоять нерухомо | Дотик — смерть |
| Міст з дощок | Коли гравець став на міст, через коротку затримку дошки по черзі падають | Падіння в тріщину = прірва |

Після респавну або перезапуску з паузи бурульки, мости й розбивні крижані стіни відновлюються.
Ворогів, лавин, вітру й шкали тепла **немає**.

### 1.6 Фінал на машині
1. У зоні 3 гравець підходить до машини в ангарі. Каністра лежить поруч і підбирається автоматично.
2. Біля машини підказка «E — сісти в машину». Без каністри замість неї підказка «Потрібне пальне».
3. Після E гравець зникає (сів у машину), машина рушає, **вибиває ворота** ангара й виїжджає на початок дороги. Тут активується чекпойнт зони 4.
4. **Водіння:** машина їде вправо з **постійною швидкістю** (газу й гальма немає). W — перейти на верхню смугу, S — на нижню. Дорога з двох смуг із `platform_rock`.
5. **Перешкоди** на смугах:
   - `ice_wall`: при зіткненні з шансом **70 %** стіна розбивається і машина їде далі, з шансом **30 %** машина ламається;
   - `tree` (та інші, не крижані): машина ламається завжди.
6. Машина зламалась → респавн на **початку дороги біля ангара**, вже в машині, усі перешкоди відновлені.
7. Колеса `car_wheel` — окремі спрайти, що крутяться. Фари `car_headlight` — світловий конус перед машиною (атмосфера).
8. **Перемога:** машина доїжджає до метеостанції й зупиняється, поруч з'являється спрайт гравця (вийшов з машини), за ~1.5 с з'являється екран **«ВИ ВИЖИЛИ!»**.

### 1.7 Перемога і поразка
- **Перемога:** доїхати до `weather_station` → екран «ВИ ВИЖИЛИ!» з кнопкою «У головне меню».
- **Поразка** (екрану Game Over немає, тільки респавн на останньому чекпойнті):
  - пішки: прірва, бурулька, шипи, здоров'я 0 через падіння;
  - у машині: машина зламалась → початок дороги.
- **Застряг** (не взяв спорядження) → кнопка «Перезапустити» → останнє багаття.

### 1.8 Інтерфейс
- **Головне меню:** фон зони 1, назва «SnowOut», кнопки «Нова гра», «Продовжити» (неактивна, якщо збереження немає), «Вихід».
- **HUD під час гри:**
  - шкала здоров'я і шкала енергії (`ui_bar_bg` + `ui_bar_fill`) з іконками (команда додасть свої, поки заглушки);
  - кнопки «Пауза» (`ui_button_pause`), «Продовжити» (`ui_button_resume`), «Перезапустити» (`ui_button_restart`) доступні протягом усієї гри;
  - рядок підказки внизу екрана.
- **Пауза:** напівпрозоре затемнення + напис «Пауза». Фізика, анімації й таймери зупинені.
- **Підказки** (тексти в `Strings.h`):
  - біля машини: «E — сісти в машину» / «Потрібне пальне»;
  - підбір предмета: «Знайдено: льодоруб» / «Знайдено: кішки» / «Знайдено: каністра пального»;
  - багаття: «Прогрес збережено»;
  - старт водіння: «W/S — змінити смугу».
- **Екран перемоги:** «ВИ ВИЖИЛИ!» + кнопка «У головне меню».

### 1.9 Збереження
Через `cocos2d::UserDefault` (файл у `%LOCALAPPDATA%\SnowOut\`). Зберігається:
- номер останнього активованого чекпойнта (1–4);
- чи є льодоруб;
- чи є кішки.

Зберігається при активації багаття і при підборі спорядження. «Нова гра» стирає збереження. «Продовжити» стартує з чекпойнта зі збереження: чекпойнт 4 означає старт уже в машині на початку дороги.

### 1.10 Екран
У Windows гра запускається в розгорнутому вікні в межах робочої області монітора. Розмір відновленого вікна — **1280×720**, дизайн-роздільність **1920×1080** (`ResolutionPolicy::SHOW_ALL`).

### 1.11 Звук
Музика й звуки будуть додаватися поступово. Код має бути готовий: `SoundManager` програє файл, якщо він існує, і мовчки пропускає, якщо файла ще немає.

### 1.12 Рішення, які прийняв я (не з ваших відповідей; можна змінити)
- Усі числові значення в `Config.h` (швидкості, висоти, шкода) — стартові, для подальшого балансу. Шанси 70/30 — ваші.
- `player_jump.png` — поза **падіння** (коли персонаж падає не після стрибка, наприклад зійшов з краю). `player_jump_1/2/3` — відштовхування / політ / приземлення.
- Чекпойнт зони 4 активується, коли гравець сідає в машину. Багаття біля початку дороги стоїть для візуальної єдності.
- Під час лазіння на верхньому краю стіни, при утриманні W, персонажа виштовхує вгору й убік (напрям задається для кожної стіни в коді зони), і він стає на платформу над стіною.
- Після перемоги збереження стирається.
- У версії для здачі тестові клавіші, вільну камеру, відображення фізичних тіл і статистику FPS прибрано. Згадки в етапах розробки описують попередні перевірки.
- Іконки здоров'я й енергії, поки ваших немає: тимчасово `ui_warmth.png` для здоров'я і `ui_fuel.png` для енергії.

---

## 2. Класи

Система координат: одиниця = 1 піксель дизайн-роздільності. Початок світу (0,0) — лівий нижній кут зони 1, вісь Y вгору. Усі ігрові об'єкти — діти одного вузла `_world`, який **не рухається** (рухається камера), тож локальні координати `_world` = світові координати.

### 2.1 Загальні файли (тільки заголовки)

**`Config.h`** — `namespace Config { constexpr ... }`. Стартові значення:
```
DESIGN_W = 1920, DESIGN_H = 1080
GRAVITY = -2200
PLAYER_SCALE = 0.45            // 256x384 -> ~115x173
PLAYER_BODY_W = 16, PLAYER_BODY_H = 150
WALK_SPEED = 300, RUN_SPEED = 520
JUMP_SPEED = 950               // висота стрибка ~ v^2/(2g) ≈ 205 px
GROUND_ACCEL = 6000            // фактично миттєво
ICE_ACCEL = 500, ICE_DECEL = 250   // ковзання без кішок
CLIMB_SPEED = 220
CLIMB_TOP_PUSH_Y = 600, CLIMB_TOP_PUSH_X = 250
HEALTH_MAX = 100
SAFE_FALL_HEIGHT = 400, FALL_DAMAGE_PER_PX = 0.15
ENERGY_MAX = 100, ENERGY_DRAIN = 30 /с, ENERGY_REGEN = 20 /с
ENERGY_REGEN_DELAY = 0.6 с, ENERGY_MIN_TO_RUN = 15
INTERACT_DISTANCE = 160
RESPAWN_DELAY = 0.8 с
ICICLE_WARN_TIME = 0.7 с, ICICLE_GRAVITY = 2500, ICICLE_TRIGGER_HALF_W = 120
BRIDGE_COLLAPSE_DELAY = 0.4 с, BRIDGE_PLANK_INTERVAL = 0.08 с
CAMERA_LERP = 6.0, CAMERA_LOOK_AHEAD_X = 200
CAR_SPEED = 700, LANE_SWITCH_TIME = 0.25 с, LANE_GAP = 120
ICE_WALL_BREAK_CHANCE = 0.7
VICTORY_DELAY = 1.5 с
// масштаби спрайтів:
PLATFORM_SCALE = 0.5 (тайл 256x64), ICE_WALL_SCALE = 0.6 (115x230),
ICICLE_SCALE = 0.6, PLANK_SCALE = 0.6, ITEM_SCALE = 0.5, CAMPFIRE_SCALE = 0.8,
CAR_SCALE = 0.5, WHEEL_SCALE = 0.35, TREE_SCALE = 0.6
```
Там само категорії фізики:
```
enum PhysicsCategory : int { CAT_PLAYER = 1, CAT_GROUND = 2, CAT_ICE = 4, CAT_WALL = 8 };
```
Фізику використовуємо **тільки для твердих зіткнень** (гравець ↔ платформи, розбивні стіни, дошки мосту, ворота). Усі тригери (предмети, багаття, бурульки, шипи, зони смерті, стіни для лазіння, зони взаємодії, водіння) перевіряються простим перетином прямокутників `Rect::intersectsRect` в `update()`.

Важливо: розбивна стіна має бути вищою за висоту стрибка (230 > 205), інакше її перестрибнуть.

**`Assets.h`** — `namespace Assets { constexpr const char* ... }` з усіма шляхами (див. розділ 3), плюс функція `std::string playerFrame(const std::string& set, const std::string& name)` → `"res/Player/<set>/player_<name>.png"`.

**`Strings.h`** — `namespace Str { constexpr const char* NEW_GAME = "Нова гра"; ... }` з усіма текстами з 1.8.

### 2.2 Сцени

**`AppDelegate`** (вже є, змінюється)
- Віконний режим (`GLViewImpl::createWithRect`) і в Debug, і в Release. У Windows вікно розгортається під час запуску.
- `setDesignResolutionSize(1920, 1080, ResolutionPolicy::SHOW_ALL)`, `setContentScaleFactor(1.0f)`, прибрати логіку small/medium/large.
- `#define USE_AUDIO_ENGINE 1`.
- Перша сцена — `MainMenuScene`.

**`MainMenuScene : cocos2d::Scene`**
- Поля: `ui::Button* _continueButton`.
- Функції:
  - `static Scene* createScene()`, `bool init()`;
  - `onNewGame()`: `SaveSystem::clear()`, потім `GameScene::createScene(SaveData{})`;
  - `onContinue()`: `GameScene::createScene(SaveSystem::load())`;
  - `onExit()`: `Director::end()`.
- Кнопки «Продовжити» — неактивна і сіра, якщо `!SaveSystem::hasSave()`.
- Зв'язки: `SaveSystem`, `GameScene`, `SoundManager`.

**`GameScene : cocos2d::Scene`** (створюється через `initWithPhysics()`)
- Поля:
  - `Node* _world`;
  - `LevelContext* _level`;
  - `Player* _player`;
  - `Car* _car`;
  - `HUD* _hud`;
  - `Background* _background`;
  - `SnowEffect* _snow`;
  - `CameraController* _camera`;
  - `InputController* _input`;
  - `GameMode _mode` (`OnFoot`, `EnteringCar`, `Driving`, `Victory`);
  - `int _activeCheckpoint`;
  - `int _currentZone`;
  - `bool _paused`;
  - `bool _respawning`.
- Функції:
  - `static Scene* createScene(const SaveData& save)`;
  - `init`;
  - `update(float dt)`: якщо пауза, нічого не робить. Інакше залежно від `_mode` оновлює гравця й об'єкти або машину й дорогу, перевіряє тригери, зону, камеру, потім ставить HUD, фон і сніг у позицію камери, і в кінці викликає `_input->endFrame()`;
  - `setPaused(bool)`: швидкість фізики 0 на паузі й 1 після відновлення, рекурсивно `pause()/resume()` для `_world`, показ оверлею. **Не** використовувати `Director::pause()`: у 3.17 фізика рахується й під час нього;
  - `killPlayer()`: стан Dead, через `RESPAWN_DELAY` викликає `respawn()`;
  - `respawn()`: `_level->resetAll()`; якщо `_activeCheckpoint == 4`, то `startDrivingAtRoadStart()`, інакше гравця ставить на точку багаття, повне здоров'я й енергія, `_camera->snapTo()`;
  - `onRestartPressed()`: знімає паузу, `respawn()` одразу;
  - `onCheckpointTouched(Campfire*)`;
  - `onPickup(Pickup*)`;
  - `tryInteract()` (клавіша E);
  - `beginEnterCar()`;
  - `startDrivingAtRoadStart()`;
  - `onCarCrashed()`;
  - `onReachedStation()`.
- Зв'язки: володіє всіма об'єктами. Інші класи повідомляють про події через `std::function` колбеки, а не через прямі виклики `GameScene`.

**`VictoryScene : cocos2d::Scene`**
- Фон зони 4 + `weather_station`, напис «ВИ ВИЖИЛИ!», кнопка «У головне меню».
- `init()` викликає `SaveSystem::clear()`.

### 2.3 Системи

**`InputController : cocos2d::Ref`**
- Поля: `EventListenerKeyboard* _listener`, `std::set<EventKeyboard::KeyCode> _down, _pressedThisFrame`.
- Функції:
  - `attach(Node* owner)`;
  - `bool isDown(Key)`, `bool wasPressed(Key)`;
  - `void endFrame()`, що очищає `_pressedThisFrame`.
- `enum class Key { Left, Right, Up, Down, Run, Action, Pause, Help }`. Відображення:
  - A → Left, D → Right, W → Up, S → Down;
  - `KEY_LEFT_SHIFT`/`KEY_RIGHT_SHIFT` → Run;
  - E → Action;
  - `KEY_ESCAPE` → Pause;
  - H → Help, відкрити або закрити інструкцію з керування.
- Перевірити, що працює з українською розкладкою: GLFW повертає фізичні клавіші.

**`CameraController`**
- Поля: `Camera* _cam` (дефолтна камера сцени), `Node* _target`, `Rect _bounds`, `Vec2 _lookAhead`.
- Функції:
  - `update(float dt)`: плавно (`CAMERA_LERP`) веде центр камери до цілі + випередження по напрямку руху, обмежує межами світу;
  - `snapTo()`;
  - `setTarget(Node*)`, `setBounds(Rect)`;
  - `Vec2 getViewOrigin()`: лівий нижній кут видимої області.
- Камера рухається через `_cam->setPosition(Vec2)`. Шар `_world` не рухати: це ламає фізичні тіла.

**`Background : Node`**
- Поля: `Sprite* _sky[2]`, `Sprite* _mountains[2][2]` (по 2 копії для безшовного повтору), `int _zone`.
- Функції:
  - `setZone(int zone, bool instant)`: кросфейд 0.8 с між зонами;
  - `updateView(Vec2 viewOrigin)`: небо фіксоване на екрані, гори зсуваються по X з коефіцієнтом 0.2 і повторюються.
- Додається до сцени з z = −100. `GameScene` щокадру ставить його в `viewOrigin`.

**`SnowEffect : Node`**
- `ParticleSnow` на ширину екрана над верхнім краєм камери. `updateView(Vec2 viewOrigin)`.

**`HUD : Layer`**
- Поля:
  - `ProgressTimer* _healthBar, _energyBar` (тип BAR, `ui_bar_fill`, поверх `ui_bar_bg`);
  - `Sprite* _healthIcon, _energyIcon`;
  - `ui::Button* _pauseBtn, _resumeBtn, _restartBtn`;
  - `Label* _hint`;
  - `LayerColor* _pauseOverlay`.
- Функції:
  - `setHealth(float 0..1)`, `setEnergy(float 0..1)`;
  - `setPausedView(bool)`;
  - `showMessage(const std::string&, float seconds)`;
  - `setPrompt(const std::string&)`: постійна підказка, поки гравець біля об'єкта; порожній рядок ховає;
  - `updateView(Vec2 viewOrigin)`.
- Колбеки: `std::function<void()> onPause, onResume, onRestart`.
- z = 100, щокадру ставиться в `viewOrigin`.

**`SaveSystem`** (статичний)
- `struct SaveData { bool exists=false; int checkpoint=1; bool hasAxe=false; bool hasCrampons=false; }`.
- `static bool hasSave()`, `static SaveData load()`, `static bool save(const SaveData&)`, `static void clear()`.
- Ключі `UserDefault`: `save_exists`, `checkpoint_number`, `has_axe`, `has_crampons`.

**`SoundManager`** (сінглтон)
- Функції: `getInstance()`, `playMusic(const char* path, bool loop=true)`, `stopMusic()`, `playSfx(const char* path)`, `setVolume(float)`.
- Перевіряє `FileUtils::isFileExist`; відсутній файл пропускає. Використовує `cocos2d::experimental::AudioEngine`.

### 2.4 Рівень

**`GameObject : cocos2d::Node`** — базовий клас об'єктів рівня.
- `virtual void reset() {}`: повернути стан при респавні.
- `virtual Rect getWorldRect() const`: прямокутник для тригерів.

**`LevelContext`** — дані рівня.
- Поля:
  - `Node* world`;
  - `std::vector<Platform*> platforms`;
  - `std::vector<IceWall*> iceWalls`;
  - `std::vector<Pickup*> pickups`;
  - `std::vector<Campfire*> campfires` (кожне багаття має явний номер чекпойнта);
  - `std::vector<Icicle*> icicles`;
  - `std::vector<Spikes*> spikes`;
  - `std::vector<CollapsingBridge*> bridges`;
  - `std::vector<Rect> deathZones`;
  - `std::vector<Rect> zoneBounds` (4 шт.);
  - `Rect worldBounds`;
  - `Hangar* hangar`;
  - `RoadSection* road`;
  - `WeatherStation* station`.
- Хелпери для коду зон:
  - `Platform* addPlatform(Vec2 leftBottom, int tiles, PlatformType)`;
  - `IceWall* addBreakableWall(Vec2 bottomCenter)`;
  - `IceWall* addClimbWall(Vec2 bottomCenter, int segments, int exitDir)`;
  - `Pickup* addPickup(PickupType, Vec2)`;
  - `Campfire* addCampfire(Vec2 position, int index)`;
  - `Icicle* addIcicle(Vec2 top)`;
  - `Spikes* addSpikes(Vec2 leftBottom, float width)`;
  - `CollapsingBridge* addBridge(Vec2 leftTop, int planks)`;
  - `void addDeathZone(Rect)`;
  - `Sprite* addDecor(const char* path, Vec2 pos, float scale, int z = -10)`;
  - `void addTunnel(Rect area)`.
- `void resetAll()` викликає `reset()` для бурульок і мостів.
- `int zoneAt(Vec2 p)`.

**`LevelBuilder`**
- `static void build(LevelContext& ctx, const SaveData& save)` викликає `buildZone1..4(ctx)`, потім ховає вже зібрані предмети (за `save`).

**`Zone1.cpp` … `Zone4.cpp`** — функції `void buildZoneN(LevelContext& ctx)`. Кожна зона в окремому файлі, щоб троє людей не конфліктували. Оголошення в `Zones.h`.

**`Platform : GameObject`**
- `enum class PlatformType { Rock, Ice }`.
- Поля: `PlatformType type`, `int tiles`.
- Будує ряд спрайтів `platform_rock`/`platform_ice` по горизонталі й статичне тіло-прямокутник. Категорія `CAT_GROUND` або `CAT_ICE`, тег вузла = тип (для визначення поверхні під ногами).

**`IceWall : GameObject`**
- `enum class IceWallMode { Breakable, Climbable }`.
- Поля: `mode`, `bool broken`, `int segments` (скільки спрайтів по вертикалі), `int exitDir` (−1/+1, для лазіння).
- Breakable: статичне тіло `CAT_WALL`; `breakWall()` запускає анімацію і звук, вимикає фізичне тіло та позначає стіну розбитою. `reset()` зупиняє анімацію, відновлює стіну й вмикає її фізичне тіло.
- Climbable: без тіла, `Rect getClimbRect()`, `float getTopY()`. Спрайт трохи темніший (`setColor`), щоб відрізнявся від розбивної стіни.

**`Pickup : GameObject`**
- `enum class PickupType { Axe, Crampons, Fuel }`.
- Поля: `type`, `bool collected`.
- Анімація: покачування вгору-вниз. `collect()` — анімація зникнення, `collected = true`.

**`Campfire : GameObject`**
- Поля: `int index`, `Vec2 spawnPoint`, `bool activated`.
- Мерехтіння (`RepeatForever` scale/opacity). `activate()`.

**`Icicle : GameObject`**
- `enum State { Hanging, Warning, Falling, Shattered }`.
- Поля: `Vec2 startPos`, `Rect triggerRect`, `float timer`, `float velocityY`.
- `update(dt, const Rect& playerRect)`, `Rect getHitRect()`.
- Падає вручну (без фізики), розбивається об першу платформу під собою (`groundY` рахується при створенні) або за межею світу. `reset()` повертає в Hanging.

**`Spikes : GameObject`**
- Ряд шипів по ширині. Текстура `res/Environment/spikes.png`; поки її немає, заглушка з трикутників `DrawNode`. `getWorldRect()` — зона ураження.

**`CollapsingBridge : GameObject`**
- `enum State { Intact, Triggered, Collapsing, Collapsed }`.
- Поля: `std::vector<Sprite*> planks`, `std::vector<Vec2> plankStart`, `float timer`, `int nextPlank`.
- Кожна дошка — спрайт зі статичним тілом. `update(dt, const Rect& playerFeetRect)`: гравець став на міст → через `BRIDGE_COLLAPSE_DELAY` дошки по черзі прибирають тіло й падають (`MoveBy` + `RotateBy` + `FadeOut`). `reset()` відновлює.

**`Hangar : GameObject`**
- Поля: `Sprite* building`, `Sprite* gate` (зі статичним тілом), `Vec2 carParkPos`, `Rect interactRect`, `bool gateBroken`.
- `smashGate()` — ворота відлітають і зникають, тіло прибирається.

**`WeatherStation : GameObject`**
- Спрайт `weather_station`, `float stopX` (де зупиняється машина), `Vec2 playerExitPos`.

### 2.5 Гравець

**`Player : cocos2d::Node`**
- Позиція вузла = **точка між ногами** (низ по центру). Спрайт з anchor (0.5, 0).
- Тіло: `PhysicsBody::createBox(Size(PLAYER_BODY_W, PLAYER_BODY_H), PhysicsMaterial(1, 0, 0), Vec2(0, PLAYER_BODY_H/2))`, `setRotationEnable(false)`, категорія `CAT_PLAYER`, зіткнення з `CAT_GROUND|CAT_ICE|CAT_WALL`.
- `enum class PlayerState { Idle, Walk, Run, JumpStart, Airborne, Falling, Land, Climb, Dead, InCar }`.
- Поля:
  - `Sprite* _sprite`, `PhysicsBody* _body`, `InputController* _input`, `PhysicsWorld* _physics`;
  - `PlayerState _state`, `int _facing`;
  - `float _health`, `_energy`, `_regenDelay`;
  - `bool _hasAxe`, `_hasCrampons`;
  - `bool _grounded`, `PlatformType _groundType`;
  - `float _airPeakY`;
  - `IceWall* _climbWall`, `std::string _animKey`.
- Функції:
  - `static Player* create(InputController*, PhysicsWorld*)`;
  - `void update(float dt, const std::vector<IceWall*>& climbWalls)`;
  - `void setGear(bool axe, bool crampons)`, що перемикає набір анімацій;
  - `std::string gearSet() const`;
  - `void respawnAt(Vec2)`, `void takeDamage(float)`, `void healFull()`, `void die()`, `void setInCar(bool)`;
  - `bool isDead() const`, `float healthRatio() const`, `float energyRatio() const`;
  - `Rect getBodyRect() const`, `Rect getFeetRect() const`, `bool hasAxe() const`, `bool hasCrampons() const`.
- Колбеки: `onDied`, `onHealthChanged`, `onLanded(float fallHeight)`.
- Логіка:
  - **Земля:** 2 `rayCast` вниз від лівого й правого краю ніг на 8 px. Тип поверхні — за тегом вузла тіла, у яке влучили.
  - **Горизонталь:** цільова швидкість ±WALK/RUN. На камені або з кішками швидкість `velocity.x` ставиться одразу. На льоду без кішок вона наближається до цілі з `ICE_ACCEL` (при розгоні) / `ICE_DECEL` (без натиснутих клавіш).
  - **Енергія:** біг можливий, якщо `_energy > 0` (почати біг — якщо `>= ENERGY_MIN_TO_RUN`). Мінус `ENERGY_DRAIN*dt`. Без бігу після `ENERGY_REGEN_DELAY` плюс `ENERGY_REGEN*dt`.
  - **Стрибок:** W + `_grounded` + не біля стіни для лазіння з кішками → `velocity.y = JUMP_SPEED`, стан JumpStart (кадр `jump_1`) → Airborne (`jump_2`). Приземлення → Land (`jump_3`, ~0.12 с) → Idle/Walk.
  - **Падіння з висоти:** у повітрі запам'ятовувати максимальну Y (`_airPeakY`). При приземленні `h = _airPeakY - y`; якщо `h > SAFE_FALL_HEIGHT`, то `takeDamage((h - SAFE) * FALL_DAMAGE_PER_PX)`. Здоров'я 0 → `die()`.
  - **Лазіння:** якщо гравець перетинає `getClimbRect()` стіни з режимом Climbable і є кішки, W вмикає стан Climb: `_body->setGravityEnable(false)`, `velocity = (0, ±CLIMB_SPEED)` за W/S, 0 без клавіш, кадр `player_climb` (під час руху легке покачування). A/D → злізти: гравітація назад, невеликий поштовх убік. Досягнув верху (`y >= wall->getTopY() - 20`) з W → поштовх `(exitDir*CLIMB_TOP_PUSH_X, CLIMB_TOP_PUSH_Y)` і вихід зі стану. Низ стіни з S → злізти. При виході зі стану `_airPeakY = y`.
  - Без кішок біля стіни W робить звичайний стрибок.

**`PlayerAnimations`** (статичний)
- `static void preload()`: для кожного набору (`base`, `axe`, `crampons`, `full`) кладе в `AnimationCache` анімації `"<set>_walk"` (7 кадрів, 0.09 с), `"<set>_run"` (8 кадрів, 0.07 с), а одиночні кадри `idle`, `jump`, `jump_1`, `jump_2`, `jump_3`, `climb` — у `SpriteFrameCache` під іменами `"<set>_idle"` тощо.
- `static Animation* get(set, name)`, `static SpriteFrame* frame(set, name)`.

### 2.6 Машина й дорога

**`Car : cocos2d::Node`**
- Позиція = низ по центру.
- `enum class CarState { Parked, Cutscene, Driving, Crashed, Stopped }`.
- Поля: `Sprite* _body`, `Sprite* _wheels[2]`, `Sprite* _headlight` (`BlendFunc::ADDITIVE`, opacity ~180), `int _lane` (0 нижня, 1 верхня), `bool _switching`, `float _speed`, `CarState _state`.
- Функції:
  - `create()`;
  - `void update(float dt)`: рух по X зі `_speed`, оберт коліс `angle += speed*dt / radius`;
  - `void startDriving(float speed)`, `void stop()`;
  - `void switchLane(int dir, float laneY0, float laneY1)`: `MoveTo` за `LANE_SWITCH_TIME`, під час переходу інше перемикання ігнорується;
  - `void crash()`: тремтіння + червоний відтінок, стан Crashed;
  - `Rect getHitRect()`, `int getLane()`;
  - `void placeAt(Vec2, int lane)`.
- Фізичного тіла немає.

**`RoadObstacle : GameObject`**
- `enum class ObstacleType { IceWall, Tree }`.
- Поля: `type`, `int lane`, `bool destroyed`.
- `Rect getHitRect()`, `void shatter()` (тільки для IceWall), `reset()` (`destroyed = false`, видимий).

**`RoadSection : cocos2d::Node`**
- Поля: `float startX`, `endX`, `laneY[2]`, `std::vector<RoadObstacle*> obstacles`.
- Будує дві смуги з тайлів `platform_rock` (верхня смуга з меншим z, щоб була «позаду»).
- Функції:
  - `addObstacle(ObstacleType, int lane, float x)`;
  - `void update(float dt, Car* car)`: при перетині з неруйнованою перешкодою на смузі машини — для IceWall `random 0..1 < ICE_WALL_BREAK_CHANCE` → `shatter()`, інакше колбек `onCrash`; для Tree завжди `onCrash`;
  - `void resetAll()`;
  - `Vec2 getStartPos()`.
- Колбек `std::function<void()> onCrash`.

### 2.7 Схема зв'язків
```
AppDelegate → MainMenuScene → GameScene → VictoryScene → MainMenuScene
GameScene
 ├─ InputController  (Player, Car, HUD/пауза читають клавіші через нього)
 ├─ LevelContext ← LevelBuilder ← Zone1..4.cpp
 │    ├─ Platform, IceWall, Pickup, Campfire, Icicle, Spikes, CollapsingBridge (GameObject)
 │    ├─ Hangar, WeatherStation (GameObject)
 │    └─ RoadSection → RoadObstacle (GameObject)
 ├─ Player → PlayerAnimations
 ├─ Car
 ├─ CameraController (ціль: Player або Car)
 ├─ Background, SnowEffect, HUD (щокадру ставляться в позицію камери)
 └─ SaveSystem, SoundManager (статичні/сінглтон, доступні всім)
```

---

## 3. Ассети

### 3.1 Наявні в `Resources/` і де використовуються
| Файл | Розмір | Де використовується |
|---|---|---|
| `fonts/arial.ttf` | — | Усі тексти (кирилиця є) |
| `fonts/Marker Felt.ttf` | — | **Не використовується** (немає кирилиці) |
| `res/Player/base/*` | 256×384 | `Player`: без спорядження (зона 1 до тунелю) |
| `res/Player/axe/*` | 256×384 | `Player`: з льодорубом |
| `res/Player/crampons/*` | 256×384 | `Player`: тільки кішки (у звичайній грі не трапляється, підтримується кодом) |
| `res/Player/full/*` | 256×384 | `Player`: льодоруб + кішки; також спрайт гравця біля машини у фіналі |
| `player_idle` | | Стоїть |
| `player_walk_1..7` | | Ходьба |
| `player_run_1..8` | | Біг |
| `player_jump_1..3` | | Відштовхування / політ / приземлення |
| `player_jump` | | Падіння (не після стрибка) |
| `player_climb` | | Лазіння |
| `res/Environment/platform_rock.png` | 512×128 | `Platform` Rock; дорога в `RoadSection`; стіни/стеля тунелів (заглушка) |
| `res/Environment/platform_ice.png` | 512×128 | `Platform` Ice |
| `res/Environment/ice_wall.png` | 192×384 | `IceWall` Breakable і Climbable; `RoadObstacle` IceWall |
| `res/Environment/tree.png` | 256×384 | Декор у зонах 1–3; `RoadObstacle` Tree у зоні 4 |
| `res/Environment/snow_pile.png` | 360×128 | Декор |
| `res/Items/item_axe.png` | 128×128 | `Pickup` Axe |
| `res/Items/item_crampons.png` | 128×128 | `Pickup` Crampons |
| `res/Items/item_fuel.png` | 128×128 | `Pickup` Fuel |
| `res/Scene_1/bg_z1_sky.png`, `bg_z1_mountains.png` | 1920×1080 | `Background` зона 1; фон головного меню |
| `res/Scene_1/campfire.png` | 160×120 | `Campfire` (усі 4 зони) |
| `res/Scene_1/tent_wreck.png` | 256×160 | Декор старту зони 1 |
| `res/Scene_2/bg_z2_*` | 1920×1080 | `Background` зона 2 |
| `res/Scene_2/bridge_plank.png` | 160×32 | `CollapsingBridge` |
| `res/Scene_2/icicle.png` | 64×160 | `Icicle` |
| `res/Scene_3/bg_z3_*` | 1920×1080 | `Background` зона 3 |
| `res/Scene_3/hangar_building.png` | 800×450 | `Hangar` |
| `res/Scene_3/hangar_gate.png` | 160×320 | `Hangar` (ворота) |
| `res/Scene_4/bg_z4_*` | 1920×1080 | `Background` зона 4; фон `VictoryScene` |
| `res/Scene_4/weather_station.png` | 512×400 | `WeatherStation`; `VictoryScene` |
| `res/Car/car_body.png` | 640×300 | `Car` |
| `res/Car/car_wheel.png` | 192×192 | `Car` (2 колеса, обертаються) |
| `res/Car/car_headlight.png` | 700×300 | `Car` (фари, additive) |
| `res/UI/ui_bar_bg.png`, `ui_bar_fill.png` | 300×36, 292×28 | `HUD`: шкали здоров'я й енергії |
| `res/UI/ui_button_pause/resume/restart.png` | 64×64 | `HUD`: кнопки |
| `res/UI/ui_warmth.png` | 64×64 | Шкали тепла немає; тимчасова іконка здоров'я |
| `res/UI/ui_fuel.png` | 64×64 | Пальне не витрачається; тимчасова іконка енергії |

### 3.2 Чого не вистачає (додає команда; до того працюють заглушки)
| Що | Файл (пропоноване ім'я) | Обов'язково? | Заглушка |
|---|---|---|---|
| Шипи | `res/Environment/spikes.png` | Так | Трикутники `DrawNode` |
| Тунель: фон / стіни | `res/Environment/tunnel_bg.png`, `tunnel_wall.png` | Так (для вигляду) | `LayerColor` темно-сірий + `platform_rock` |
| Іконка здоров'я | `res/UI/ui_health.png` | Так | `ui_warmth.png` |
| Іконка енергії | `res/UI/ui_energy.png` | Так | `ui_fuel.png` |
| Музика меню / гри / фіналу | `res/Audio/music_menu.mp3`, `music_game.mp3`, `music_drive.mp3` | Так | Тиша |
| Звуки | `res/Audio/sfx_jump.mp3`, `sfx_land.mp3`, `sfx_hurt.mp3`, `sfx_death.mp3`, `sfx_pickup.mp3`, `sfx_ice_break.mp3`, `sfx_icicle_crack.mp3`, `sfx_bridge.mp3`, `sfx_checkpoint.mp3`, `sfx_gate.mp3`, `sfx_car_engine.mp3`, `sfx_lane.mp3`, `sfx_car_crash.mp3`, `sfx_win.mp3`, `sfx_button.mp3` | Так | Тиша |
| Частинки (сніжинка, уламки льоду) | `res/FX/snowflake.png`, `ice_shard.png` | Ні | Вбудована текстура `ParticleSnow`, без уламків |

Імена файлів не обов'язкові, але ті, що оберете, треба вписати в `Assets.h`. Аудіо: `.mp3` або `.ogg` (обидва формати підтримуються на Windows).

### 3.3 Примітка
У `proj.win32/Debug.win32/Resources/res/` лежить стара копія папки `Enviroment elements` (з помилкою в назві). Її туди скопіювала стара збірка, у git її немає, на гру вона не впливає. Можна видалити вручну.

---

## 4. Етапи і завдання

Формат: **Що** / **Файли** / **Залежить від** / **Перевірка**. Кожне завдання закінчується робочою збіркою.

### Етап 0. Каркас (≈0.5 дня, одна людина)

**0.1 Налаштування проєкту**
- Що: додати `/utf-8` у `<ClCompile><AdditionalOptions>` для Debug і Release. В `AppDelegate.cpp` розкоментувати `#define USE_AUDIO_ENGINE 1`.
- Файли: `proj.win32/SnowOut.vcxproj`, `Classes/AppDelegate.cpp`.
- Залежить від: —
- Перевірка: збирається, запускається (поки HelloWorld).

**0.2 Екран**
- Що: розгорнуте вікно Windows із розміром 1280×720 після відновлення, дизайн-роздільністю 1920×1080 і `SHOW_ALL` в обох конфігураціях (Debug і Release), `setContentScaleFactor(1)`, FPS-статистика тільки в Debug.
- Файли: `AppDelegate.cpp`.
- Залежить від: 0.1.
- Перевірка: Debug і Release відкриваються в розгорнутому вікні в межах робочої області монітора, панель завдань залишається доступною, зображення зберігає пропорції 16:9.

**0.3 Загальні заголовки**
- Що: `Config.h`, `Assets.h`, `Strings.h` за розділами 2.1 і 3.
- Файли: нові `Classes/Config.h`, `Assets.h`, `Strings.h` + vcxproj/filters.
- Залежить від: 0.1.
- Перевірка: збирається.

**0.4 Головне меню**
- Що: `MainMenuScene`: фон зони 1, назва, 3 кнопки (поки «Продовжити» завжди неактивна). Видалити `HelloWorldScene.*` з диска й vcxproj.
- Файли: нові `MainMenuScene.h/.cpp`; `AppDelegate.cpp`; vcxproj/filters.
- Залежить від: 0.2, 0.3.
- Перевірка: меню відображається у вікні, українські літери відображаються правильно, «Вихід» закриває гру.

**0.5 Порожня ігрова сцена**
- Що: `GameScene` з фізикою (`initWithPhysics`, гравітація з `Config`), `_world`, `update`, Esc → тимчасово назад у меню. `DebugTools` з F1 (debug draw). `GameObject.h`. `SaveSystem` (повністю, він маленький). «Нова гра» → `GameScene`.
- Файли: нові `GameScene.h/.cpp`, `GameObject.h`, `DebugTools.h/.cpp`, `SaveSystem.h/.cpp`; `MainMenuScene.cpp`.
- Залежить від: 0.4.
- Перевірка: «Нова гра» відкриває порожню сцену, Esc повертає в меню, F1 не падає.

> Після етапу 0 троє працюють паралельно (розділ 5).

### Етап 1. Світ, камера, фон

**1.1 Каркас рівня**
- Що: `LevelContext` (поля й порожні хелпери), `LevelBuilder`, `Zones.h`, `Zone1.cpp`…`Zone4.cpp` з порожніми функціями. `zoneBounds` для 4 зон: пропонується кожна зона ~6000 px завширшки, кожна наступна вище за попередню.
- Файли: нові `LevelContext.h/.cpp`, `LevelBuilder.h/.cpp`, `Zones.h`, `Zone1..4.cpp`; `GameScene.cpp`.
- Залежить від: 0.5.
- Перевірка: збирається, сцена відкривається.

**1.2 Платформи**
- Що: клас `Platform` + `addPlatform`. У `Zone1.cpp` тимчасова підлога й 3–4 платформи (камінь і лід).
- Файли: нові `Platform.h/.cpp`; `LevelContext.cpp`, `Zone1.cpp`.
- Залежить від: 1.1.
- Перевірка: видно платформи; F1 показує їхні тіла.

**1.3 Камера**
- Що: `CameraController`. У `DebugTools` F2 — вільна камера стрілками (ціль — невидимий вузол).
- Файли: нові `CameraController.h/.cpp`; `DebugTools.cpp`, `GameScene.cpp`.
- Залежить від: 1.1.
- Перевірка: F2 + стрілки рухають вигляд плавно, камера не виходить за `worldBounds`.

**1.4 Фон за зонами**
- Що: `Background` з паралаксом і кросфейдом. `GameScene` визначає зону за центром камери (пізніше — за гравцем).
- Файли: нові `Background.h/.cpp`; `GameScene.cpp`.
- Залежить від: 1.3.
- Перевірка: вільною камерою перейти межу зон 1→2→3→4: фон плавно змінюється, гори зсуваються, швів немає.

**1.5 Сніг**
- Що: `SnowEffect`.
- Файли: нові `SnowEffect.h/.cpp`; `GameScene.cpp`.
- Залежить від: 1.3.
- Перевірка: сніг падає по всьому екрану при будь-якому положенні камери.

### Етап 2. Гравець

**2.1 Клавіатура**
- Що: `InputController` (A, D, W, S, Shift, E, Esc, F1–F4, 1–4). `DebugTools` і Esc переводяться на нього.
- Файли: нові `InputController.h/.cpp`; `GameScene.cpp`, `DebugTools.cpp`.
- Залежить від: 0.5.
- Перевірка: Керування працює з англійською та українською розкладками.

**2.2 Гравець стоїть**
- Що: `PlayerAnimations::preload()`, `Player` зі спрайтом `idle` і тілом. Спавн на старті зони 1, камера стежить за гравцем.
- Файли: нові `Player.h/.cpp`, `PlayerAnimations.h/.cpp`; `GameScene.cpp`.
- Залежить від: 1.2, 1.3, 2.1.
- Перевірка: гравець падає на підлогу й стоїть, не обертається. F1 показує тіло по ногах.

**2.3 Ходьба і біг**
- Що: A/D, поворот спрайта, анімації walk/run, індикатор енергії.
- Файли: `Player.cpp`.
- Залежить від: 2.2.
- Перевірка: ходить і бігає з правильними анімаціями. Енергія при бігу падає, потім відновлюється; на нулі біг вимикається.

**2.4 Стрибок і падіння**
- Що: перевірка землі через rayCast, стрибок W, анімації `jump_1/2/3`, поза падіння `player_jump`, `_airPeakY`.
- Файли: `Player.cpp`.
- Залежить від: 2.3.
- Перевірка: стрибає тільки з землі, застрибує на платформу ~180 px. Подвійного стрибка немає. Сходить з краю → поза падіння.

**2.5 Лід**
- Що: тип поверхні, ковзання без кішок. F3 у `DebugTools` видає спорядження (`setGear(true, true)`).
- Файли: `Player.cpp`, `DebugTools.cpp`.
- Залежить від: 2.4.
- Перевірка: на льоду без кішок персонаж повільно розганяється і проїжджає після відпускання клавіш. Після F3 рух як на камені, спрайт змінився на `full`.

### Етап 3. HUD і пауза

**3.1 Шкали**
- Що: `HUD` з двома шкалами й іконками-заглушками, слідує за камерою.
- Файли: нові `HUD.h/.cpp`; `GameScene.cpp`.
- Залежить від: 1.3 (дані гравця — після 2.3; до того можна викликати `setHealth/setEnergy` з тестовими значеннями).
- Перевірка: шкали в лівому верхньому куті, енергія змінюється при бігу.

**3.2 Пауза**
- Що: кнопки pause/resume/restart, Esc, оверлей «Пауза», `GameScene::setPaused`. Restart поки ставить гравця на старт зони 1.
- Файли: `HUD.cpp`, `GameScene.cpp`.
- Залежить від: 3.1.
- Перевірка: на паузі гравець і анімації завмирають, клавіші руху не діють. Продовжити — кнопкою або Esc. Перезапуск працює.

**3.3 Підказки**
- Що: `showMessage`, `setPrompt` (рядок унизу екрана, плавна поява).
- Файли: `HUD.cpp`.
- Залежить від: 3.1.
- Перевірка: тимчасова debug-клавіша показує повідомлення на 2 с.

### Етап 4. Здоров'я, смерть, чекпойнти, збереження

**4.1 Шкода від падіння**
- Що: `onLanded` → `takeDamage`; здоров'я 0 → `die()`. Шкала здоров'я в HUD.
- Файли: `Player.cpp`, `GameScene.cpp`.
- Залежить від: 2.4, 3.1.
- Перевірка: стрибок з невисокого уступу без шкоди. Падіння з ~600 px зменшує здоров'я на ~30. Кілька таких падінь — смерть.

**4.2 Смерть і респавн**
- Що: `addDeathZone`, `killPlayer`, `respawn` (із затримкою), `LevelContext::resetAll`. Тимчасова зона смерті в `Zone1.cpp`.
- Файли: `LevelContext.cpp`, `GameScene.cpp`, `Zone1.cpp`.
- Залежить від: 4.1.
- Перевірка: стрибок у прірву → через 0.8 с гравець на точці старту з повним здоров'ям, камера там само.

**4.3 Багаття**
- Що: клас `Campfire`, `addCampfire`, активація дотиком (найбільший індекс), лікування, повідомлення «Прогрес збережено». Restart → останнє багаття.
- Файли: нові `Campfire.h/.cpp`; `LevelContext.cpp`, `GameScene.cpp`, `Zone1.cpp`.
- Залежить від: 4.2, 3.3.
- Перевірка: пройти повз друге (тестове) багаття, загинути → респавн біля нього. Кнопка «Перезапустити» → те саме.

**4.4 Збереження і «Продовжити»**
- Що: збереження при активації багаття. `MainMenuScene` вмикає «Продовжити», якщо є збереження. `GameScene::createScene(SaveData)` стартує з чекпойнта.
- Файли: `SaveSystem.cpp`, `MainMenuScene.cpp`, `GameScene.cpp`.
- Залежить від: 4.3.
- Перевірка: дійти до багаття, вийти з гри, запустити → «Продовжити» активна й веде до цього багаття. «Нова гра» стартує з початку, і «Продовжити» знову неактивна, доки не дійдеш до багаття.

### Етап 5. Спорядження

**5.1 Предмети**
- Що: клас `Pickup`, автопідбір, `Player::setGear` (зміна набору анімацій), збереження при підборі, повідомлення. `LevelBuilder` ховає вже зібрані предмети.
- Файли: нові `Pickup.h/.cpp`; `LevelContext.cpp`, `LevelBuilder.cpp`, `GameScene.cpp`, `Player.cpp`.
- Залежить від: 2.5, 4.4.
- Перевірка: підбір льодоруба → спрайт `axe`; потім кішки → `full`. Загинути — спорядження лишилось. Перезапуск гри + «Продовжити» — спорядження є, предмета на мапі немає.

**5.2 Розбивна стіна**
- Що: `IceWall` Breakable, `addBreakableWall`. E біля стіни (`INTERACT_DISTANCE`) з льодорубом розбиває її.
- Файли: нові `IceWall.h/.cpp`; `LevelContext.cpp`, `GameScene.cpp`.
- Залежить від: 5.1.
- Перевірка: без льодоруба стіну не можна перестрибнути, і E не діє. З льодорубом стіна розбивається і прохід відкритий. Після смерті або перезапуску з паузи стіна видима, знову блокує прохід і повторно розбивається на E.

**5.3 Лазіння**
- Що: `IceWall` Climbable, `addClimbWall`, стан Climb у `Player`.
- Файли: `IceWall.cpp`, `Player.cpp`, `LevelContext.cpp`, `GameScene.cpp`.
- Залежить від: 5.1.
- Перевірка: без кішок вилізти неможливо. З кішками: W — вгору, S — вниз, A/D — злізти. Нагорі гравець стає на платформу. Спуск зі стіни не завдає шкоди від падіння з висоти, набраної на стіні.

### Етап 6. Небезпеки

**6.1 Шипи**
- Що: `Spikes` із заглушкою, дотик → смерть.
- Файли: нові `Spikes.h/.cpp`; `LevelContext.cpp`, `GameScene.cpp`.
- Залежить від: 4.2.
- Перевірка: торкнувся шипів → респавн. Якщо `spikes.png` відсутній, видно трикутники.

**6.2 Бурульки**
- Що: `Icicle` (попередження → падіння → розбиття), влучання → смерть, `reset`.
- Файли: нові `Icicle.h/.cpp`; `LevelContext.cpp`, `GameScene.cpp`.
- Залежить від: 4.2.
- Перевірка: бурулька тремтить, гравець встигає пробігти або відступити. Влучила → респавн, після нього бурулька знову висить.

**6.3 Міст, що обвалюється**
- Що: `CollapsingBridge`, `reset`.
- Файли: нові `CollapsingBridge.h/.cpp`; `LevelContext.cpp`, `GameScene.cpp`.
- Залежить від: 4.2.
- Перевірка: став на міст → дошки по черзі падають. Бігом його можна проскочити. Впав у тріщину → респавн, міст цілий.

### Етап 7. Наповнення зон 1–3

Для кожної зони: багаття на початку (`campfires[N]`), фон, декор (`tree`, `snow_pile`), зони смерті під усіма прірвами, межа `zoneBounds[N]`. Кожну зону робить окрема людина у своєму файлі.

**7.1 Зона 1**
- Що: старт біля `tent_wreck` і багаття 1; прості стрибки по каменю; одна ділянка льоду (навчання ковзання); бічний **тунель** з `item_axe` (`addTunnel`: темний фон, стеля й стіни з `platform_rock` або тунельні ассети); **розбивна стіна** перекриває вихід із зони; одна-дві вертикальні ділянки, де падіння завдає шкоди.
- Файли: `Zone1.cpp`, `LevelContext.cpp` (`addTunnel`).
- Залежить від: 5.2.
- Перевірка: зону можна пройти від старту до зони 2 тільки з льодорубом. Пропустив тунель → застряг біля стіни → «Перезапустити» → назад до багаття → тунель доступний.

**7.2 Зона 2**
- Що: багаття 2; тріщини з мостами; бурульки; шипи; **тунель** з `item_crampons`; ділянки `platform_ice`; **стіни для лазіння** як єдиний шлях вгору; щонайменше одна розбивна стіна.
- Файли: `Zone2.cpp`.
- Залежить від: 5.3, 6.1–6.3, 7.1 (вхід зони 2 стикується з виходом зони 1).
- Перевірка: без кішок не пройти далі першої стіни для лазіння. З кішками зону можна пройти. Небезпеки працюють і скидаються після респавну.

**7.3 Зона 3**
- Що: багаття 3; змішаний підйом (камінь, лід, стіни для лазіння); в кінці місце під ангар (поки платформа).
- Файли: `Zone3.cpp`.
- Залежить від: 7.2.
- Перевірка: зону 3 можна пройти до ангара. Цифри 1–3 (debug) телепортують на багаття відповідних зон.

### Етап 8. Ангар і пересадка

**8.1 Ангар**
- Що: `Hangar` (будівля, ворота з тілом); `Car` у стані Parked (тільки вигляд: корпус, колеса, фари); каністра `item_fuel` поруч; підказки біля машини.
- Файли: нові `Hangar.h/.cpp`, `Car.h/.cpp`; `Zone3.cpp`, `GameScene.cpp`.
- Залежить від: 7.3, 5.1.
- Перевірка: ангар з машиною всередині, ворота закриті й тверді. Каністра підбирається, після цього з'являється підказка «E — сісти в машину».

**8.2 Сісти й вибити ворота**
- Що: E → гравець ховається (`setInCar(true)`, тіло вимкнено), машина рушає, `smashGate()`, доїжджає до `road->getStartPos()`, активується чекпойнт 4, збереження, `_mode = Driving`. Камера стежить за машиною.
- Файли: `GameScene.cpp`, `Hangar.cpp`, `Car.cpp`.
- Залежить від: 8.1, 9.2 (позиція початку дороги; до 9.2 використовувати тимчасову точку).
- Перевірка: після E машина вибиває ворота і їде. Вихід з гри і «Продовжити» → старт у машині на початку дороги.

### Етап 9. Водіння (зона 4)

**9.1 Машина їде**
- Що: `Car::update` (постійна швидкість, оберт коліс), F4 у `DebugTools` ставить машину на початок дороги в режимі Driving.
- Файли: `Car.cpp`, `DebugTools.cpp`, `GameScene.cpp`.
- Залежить від: 1.3 (потрібна тільки камера, тому можна робити паралельно з етапами 2–7). Якщо `Car.h/.cpp` ще немає, їх створює це завдання, а 8.1 тільки використовує.
- Перевірка: F4 → машина їде вправо, колеса крутяться, фари світять, камера стежить.

**9.2 Дорога і смуги**
- Що: `RoadSection` (2 смуги з `platform_rock`), W/S перемикають смугу, побудова дороги в `Zone4.cpp`, багаття 4 біля початку дороги (декор + точка чекпойнта).
- Файли: нові `RoadSection.h/.cpp`; `Zone4.cpp`, `GameScene.cpp`, `Car.cpp`.
- Залежить від: 9.1.
- Перевірка: W/S плавно перемикають смугу. Повторне натискання під час переходу ігнорується. Дорога безперервна до кінця.

**9.3 Перешкоди**
- Що: `RoadObstacle` (`ice_wall`, `tree`), зіткнення, шанс 70/30, `crash()` → `onCarCrashed` → респавн на початку дороги, `resetAll`. Розставити перешкоди по всій дорозі (обидві смуги, з проміжками, щоб їх можна було об'їхати).
- Файли: нові `RoadObstacle.h/.cpp`; `RoadSection.cpp`, `Zone4.cpp`, `GameScene.cpp`.
- Залежить від: 9.2, 4.2.
- Перевірка: удар у дерево → завжди поломка й респавн. Удар у крижану стіну приблизно в 7 із 10 випадків її розбиває (перевірити ~10 разів). Після респавну всі перешкоди на місці.

**9.4 Фініш**
- Що: `WeatherStation` в кінці дороги. Машина зупиняється на `stopX`, поруч з'являється спрайт гравця (`full/player_idle`), через `VICTORY_DELAY` перехід на `VictoryScene`.
- Файли: нові `WeatherStation.h/.cpp`, `VictoryScene.h/.cpp`; `Zone4.cpp`, `GameScene.cpp`.
- Залежить від: 9.3.
- Перевірка: доїхав → гравець біля машини → «ВИ ВИЖИЛИ!» → «У головне меню». «Продовжити» в меню неактивна.

### Етап 10. Звук

**10.1 SoundManager**
- Що: клас, папка `Resources/res/Audio/`, шляхи в `Assets.h`, виклики в подіях:
  - стрибок, приземлення, шкода, смерть, підбір, розбиття льоду, тріск бурульки, міст, багаття, ворота;
  - двигун: цикл під час водіння;
  - зміна смуги, аварія, перемога, кнопки;
  - музика меню, гри й фіналу.
- Файли: нові `SoundManager.h/.cpp`; `Assets.h` і місця подій.
- Залежить від: 0.3. Виклики додаються в класи, коли ті вже існують.
- Перевірка: без аудіофайлів гра працює. Поклав будь-який `.mp3` під потрібним ім'ям → звучить.

### Етап 11. Фінал

**11.1 Інтеграція й баланс**
- Що: пройти гру від «Нова гра» до «ВИ ВИЖИЛИ!», підкрутити `Config.h`, прибрати тимчасові заглушки, замінити заглушки на ассети, які додала команда.
- Файли: `Config.h`, `Zone*.cpp`, `Assets.h`.
- Залежить від: усіх попередніх.
- Перевірка: чекліст 11.3.

**11.2 Release**
- Що: зібрати Release/Win32, перевірити, що `proj.win32/Release.win32/` містить exe, dll і `Resources`. Запустити на іншому ПК (може знадобитися Microsoft Visual C++ Redistributable x86).
- Залежить від: 11.1.
- Перевірка: гра стартує у вікні з папки Release на чистому ПК.

**11.3 Фінальний чекліст**
- [ ] Меню: «Нова гра», «Продовжити» (стан правильний), «Вихід».
- [ ] Ходьба, біг (енергія), стрибок, лід без/з кішками.
- [ ] Падіння з висоти завдає шкоди; здоров'я 0 → респавн; багаття лікує.
- [ ] Прірва, бурулька, шипи → респавн на останньому багатті; бурульки й мости відновлюються.
- [ ] Льодоруб (зона 1) розбиває стіни на E; кішки (зона 2) — лазіння W/S, A/D.
- [ ] Спорядження зберігається після смерті й перезапуску гри.
- [ ] «Перезапустити» → останнє багаття. Пауза: кнопки й Esc.
- [ ] Фон змінюється по зонах, сніг падає, камера по обох осях.
- [ ] Каністра → E → ворота вибиті → водіння W/S.
- [ ] Дерево → поломка; крижана стіна → 70/30; поломка → початок дороги.
- [ ] Метеостанція → гравець біля машини → «ВИ ВИЖИЛИ!».
- [ ] Український текст скрізь відображається правильно.
- [ ] Відсутні аудіофайли не ламають гру.

---

## 5. Паралельна робота (3 людини)

### 5.1 Розподіл
Етап 0 робить **одна** людина (≈пів дня). Тим часом двоє інших готують ассети з розділу 3.2 (шипи, тунель, іконки, перші звуки) і читають цей план.

| Людина | Напрям | Завдання (по порядку) |
|---|---|---|
| **A — Гравець** | Керування й механіки персонажа | 2.1 → 2.2 → 2.3 → 2.4 → 2.5 → 4.1 → 5.1 → 5.2 → 5.3 → допомога з 7.2 |
| **B — Світ** | Рівень, фон, небезпеки, зони 1–3 | 1.1 → 1.2 → 1.3 → 1.4 → 1.5 → 6.1 → 6.2 → 6.3 → 7.1 → 7.2 → 7.3 → 8.1 |
| **C — Інтерфейс і фінал** | HUD, збереження, водіння, звук | 3.1 → 3.2 → 3.3 → 4.2 → 4.3 → 4.4 → 9.1 → 9.2 → 9.3 → 9.4 → 8.2 → 10.1 |

Етап 11 роблять усі разом.

Ключові точки очікування:
- A для 2.2 чекає 1.2 і 1.3 від B. Це перші завдання B, тож зазвичай вони готові того ж дня. До того A робить 2.1.
- C для 3.1 потрібна тільки камера (1.3). До того C робить `SaveSystem` / `SoundManager` (10.1 можна почати раніше, лише сам клас).
- C робить водіння (9.x) **незалежно від зон 1–3**, бо F4 одразу ставить машину на дорогу.
- 5.1 (A) чекає 4.4 (C). 7.1 (B) чекає 5.2 (A). 7.2 (B) чекає 5.3 (A) і власні 6.x.
- 8.2 (C) чекає 8.1 (B).

### 5.2 Орієнтовний графік (сьогодні 26.11)
| Дати | A | B | C |
|---|---|---|---|
| 27.11 | 0.x (хтось один) → 2.1 | ассети → 1.1, 1.2, 1.3 | ассети → `SaveSystem`, `SoundManager` |
| 28–29.11 | 2.2–2.5 | 1.4, 1.5, 6.1 | 3.1–3.3, 4.2 |
| 30.11–01.12 | 4.1, 5.1 | 6.2, 6.3 | 4.3, 4.4, 9.1 |
| 02–03.12 | 5.2, 5.3 | 7.1 | 9.2, 9.3 |
| 04.12 | допомога з 7.2/7.3 | 7.2, 7.3 | 9.4, 10.1 |
| 05.12 | 8.1 разом з B, баги | 8.1 | 8.2, звуки |
| 06.12 | 11.1–11.3 (усі) — **здати до 18:00**, запас до 23:59 | | |

### 5.3 Як не заважати один одному
- **Кожен клас — свій файл.** Зони — `Zone1.cpp` … `Zone4.cpp`, у кожної один власник у конкретний момент.
- **`GameScene.cpp` — гаряча точка.** Зміни в ньому мінімальні: створити об'єкт, викликати `update`, підписатися на колбек. Перед правкою `git pull`, після — швидкий коміт.
- **`SnowOut.vcxproj` / `.filters`** змінюють усі. При конфлікті **залишати обидва рядки** `<ClCompile>`/`<ClInclude>` і перевіряти, що збірка проходить.
- `Config.h`, `Assets.h`, `Strings.h`: тільки **додавати** рядки, не переставляти чужі.
- Гілки: кожен працює у своїй гілці (`player`, `world`, `ui-drive`) і зливає в `main` після кожного завдання, коли збірка проходить. У `main` завжди лежить робоча гра.
- Debug-клавіші (F1–F4, 1–4) дають змогу тестувати свою частину без чужої: водіння без проходження рівня, лазіння без пошуку кішок.

А – Глеб Андрій
В – Крупчин Владислав
С – Білецький Святослав
