#ifndef __GGNET_SCENE_H__
#define __GGNET_SCENE_H__

#include "cocos2d.h"
#include <vector>
#include <string>
#include <map>

class GGNetScene : public cocos2d::Scene {
public:
    static cocos2d::Scene* createScene();
    virtual bool init() override;
    virtual void update(float dt) override;

    CREATE_FUNC(GGNetScene);

private:
    static const int COLS = 32;
    static const int ROWS = 20;
    static const int TILE = 32;

    enum TileType {
        EMPTY = 0,
        WALL = 1,
        SPIKE = 2,
        BOUNCE = 3,
        LASER_H = 4,
        LASER_V = 5,
        BOOST_R = 6,
        BOOST_L = 7,
        GRAVITY = 8,
        COIN = 9,
        GOAL = 10,
        SPAWN = 11
    };

    enum GameMode {
        MODE_PLAY,
        MODE_EDITOR
    };

    enum TouchAction {
        ACT_NONE = 0,
        ACT_LEFT,
        ACT_RIGHT,
        ACT_JUMP,
        ACT_EDITOR,
        ACT_RESTART,
        ACT_NEXT_LVL,
        ACT_PREV_LVL,
        ACT_BRUSH_NEXT,
        ACT_SAVE,
        ACT_ERASE_TOGGLE
    };

    struct TouchButton {
        TouchAction action;
        cocos2d::Rect bounds;
        std::string label;
        bool editorOnly;
        bool playOnly;
    };

    struct LevelData {
        std::string name;
        int grid[ROWS][COLS];
    };

    std::vector<LevelData> _levels;
    int _activeGrid[ROWS][COLS];
    int _currentLevel = 0;
    GameMode _mode = MODE_PLAY;
    TileType _selectedBrush = WALL;
    bool _touchEraseMode = false;

    // Player state
    cocos2d::Vec2 _playerPos;
    cocos2d::Vec2 _playerVel;
    const float _playerW = 26.0f;
    const float _playerH = 26.0f;
    bool _onGround = false;
    int _gravDir = 1;
    float _boostTimer = 0.0f;
    int _facing = 1;

    // Input flags (Keyboard + Touch)
    bool _keyLeft = false;
    bool _keyRight = false;
    bool _keyJump = false;

    bool _touchLeft = false;
    bool _touchRight = false;
    bool _touchJump = false;

    std::vector<TouchButton> _buttons;
    std::map<int, TouchAction> _activeTouches;
    int _paintTouchId = -1;

    // Stats & timers
    int _coinsCollected = 0;
    int _totalCoins = 0;
    int _deaths = 0;
    float _globalTime = 0.0f;

    // Nodes
    cocos2d::DrawNode* _mapDrawNode = nullptr;
    cocos2d::DrawNode* _catDrawNode = nullptr;
    cocos2d::DrawNode* _uiDrawNode = nullptr;
    cocos2d::Node* _btnLabelsNode = nullptr;
    cocos2d::Label* _hudLabel = nullptr;

    void initOfficialLevels();
    void initTouchButtons();
    void loadLevel(int index);
    void saveCustomLevel();
    void killPlayer();
    bool isLaserActive() const;
    bool checkOverlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) const;
    std::string getBrushName(TileType brush) const;

    void drawWorld();
    void drawWhiteCat();
    void drawTouchUI();
    void updateHUD();

    // Keyboard & Mouse (Desktop)
    void onKeyPressed(cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event);
    void onKeyReleased(cocos2d::EventKeyboard::KeyCode keyCode, cocos2d::Event* event);
    void onMouseDown(cocos2d::Event* event);
    void onMouseMove(cocos2d::Event* event);
    void handleEditorPaint(const cocos2d::Vec2& location, bool erase);

    // Touch (Android / Mobile - EventListenerTouchOneByOne)
    bool onTouchBegan(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchMoved(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchEnded(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchCancelled(cocos2d::Touch* touch, cocos2d::Event* event);
    void syncTouchMovementFlags();
    void triggerSingleButtonAction(TouchAction action);
};

#endif // __GGNET_SCENE_H__
