#include "GGNetScene.h"
#include <cmath>
#include <fstream>

USING_NS_CC;

Scene* GGNetScene::createScene() {
    return GGNetScene::create();
}

bool GGNetScene::init() {
    if (!Scene::init()) return false;

    auto bg = LayerColor::create(Color4B(18, 22, 36, 255));
    this->addChild(bg, 0);

    _mapDrawNode = DrawNode::create();
    this->addChild(_mapDrawNode, 1);

    _catDrawNode = DrawNode::create();
    this->addChild(_catDrawNode, 2);

    _uiDrawNode = DrawNode::create();
    this->addChild(_uiDrawNode, 4);

    _btnLabelsNode = Node::create();
    this->addChild(_btnLabelsNode, 5);

    _hudLabel = Label::createWithSystemFont("GGNet | Level 1/22", "Arial", 18);
    _hudLabel->setAnchorPoint(Vec2(0, 1));
    _hudLabel->setPosition(Vec2(14, 632));
    _hudLabel->setTextColor(Color4B::WHITE);
    this->addChild(_hudLabel, 6);

    // Keyboard listener (Desktop)
    auto keyListener = EventListenerKeyboard::create();
    keyListener->onKeyPressed = CC_CALLBACK_2(GGNetScene::onKeyPressed, this);
    keyListener->onKeyReleased = CC_CALLBACK_2(GGNetScene::onKeyReleased, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keyListener, this);

    // Mouse listener (Desktop Editor)
    auto mouseListener = EventListenerMouse::create();
    mouseListener->onMouseDown = CC_CALLBACK_1(GGNetScene::onMouseDown, this);
    mouseListener->onMouseMove = CC_CALLBACK_1(GGNetScene::onMouseMove, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(mouseListener, this);

    // Single-touch listener (Mobile / Android on-screen controls & touch painting)
    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->setSwallowTouches(true);
    touchListener->onTouchBegan = CC_CALLBACK_2(GGNetScene::onTouchBegan, this);
    touchListener->onTouchMoved = CC_CALLBACK_2(GGNetScene::onTouchMoved, this);
    touchListener->onTouchEnded = CC_CALLBACK_2(GGNetScene::onTouchEnded, this);
    touchListener->onTouchCancelled = CC_CALLBACK_2(GGNetScene::onTouchCancelled, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(touchListener, this);

    initTouchButtons();
    initOfficialLevels();
    loadLevel(0);
    drawTouchUI();

    this->scheduleUpdate();
    return true;
}

void GGNetScene::initTouchButtons() {
    _buttons.clear();

    // Play Mode Controls (Bottom Left & Bottom Right)
    _buttons.push_back({ACT_LEFT,  Rect(24,  24, 96, 84),  "<",     false, true});
    _buttons.push_back({ACT_RIGHT, Rect(136, 24, 96, 84),  ">",     false, true});
    _buttons.push_back({ACT_JUMP,  Rect(890, 24, 110, 84), "JUMP",  false, true});

    // Top-Right Utility Controls (Always visible)
    _buttons.push_back({ACT_PREV_LVL, Rect(660, 594, 52, 36), "<LV",   false, false});
    _buttons.push_back({ACT_NEXT_LVL, Rect(720, 594, 52, 36), "LV>",   false, false});
    _buttons.push_back({ACT_RESTART,  Rect(780, 594, 72, 36), "RETRY", false, false});
    _buttons.push_back({ACT_EDITOR,   Rect(860, 594, 144, 36), "EDITOR", false, false});

    // Editor Mode Controls (Bottom Bar)
    _buttons.push_back({ACT_BRUSH_NEXT,   Rect(24,  20, 170, 54), "TILE",  true, false});
    _buttons.push_back({ACT_ERASE_TOGGLE, Rect(208, 20, 140, 54), "ERASE", true, false});
    _buttons.push_back({ACT_SAVE,         Rect(362, 20, 120, 54), "SAVE",  true, false});
}

void GGNetScene::initOfficialLevels() {
    _levels.clear();
    for (int lv = 0; lv < 22; ++lv) {
        LevelData L;
        L.name = "Official Level " + std::to_string(lv + 1);
        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                if (r == 0 || r == ROWS - 1 || c == 0 || c == COLS - 1)
                    L.grid[r][c] = WALL;
                else
                    L.grid[r][c] = EMPTY;
            }
        }
        L.grid[2][2] = SPAWN;
        L.grid[2][COLS - 3] = GOAL;

        int step = 3 + (lv % 4);
        for (int c = 4; c < COLS - 4; c += step) {
            int h = 3 + ((c + lv * 2) % 9);
            if (h > ROWS - 5) h = ROWS - 5;
            L.grid[h][c] = WALL;
            if (c + 1 < COLS - 2) L.grid[h][c + 1] = WALL;

            if (lv >= 1 && (c + lv) % 5 == 0) {
                L.grid[1][c] = SPIKE;
            }
            if (lv >= 2 && (c + lv) % 7 == 0) {
                L.grid[1][c] = BOUNCE;
            }
            if (lv >= 3 && (c + lv) % 6 == 0 && h < ROWS - 5) {
                L.grid[h + 1][c] = BOOST_R;
            }
            if (lv >= 4 && (c + lv) % 8 == 0 && h > 4) {
                L.grid[h - 1][c] = LASER_H;
            }
            if (lv >= 6 && (c + lv) % 9 == 0 && h < ROWS - 6) {
                L.grid[h + 2][c] = LASER_V;
            }
            if (lv >= 8 && (c + lv) % 11 == 0 && h < ROWS - 5) {
                L.grid[h + 1][c + 1] = GRAVITY;
            }
            if ((c + lv) % 4 == 0 && h < ROWS - 3) {
                L.grid[h + 1][c] = COIN;
            }
        }

        if (lv >= 5) {
            for (int c = 6; c <= 10; ++c) {
                L.grid[1][c] = BOOST_R;
            }
            L.grid[1][12] = BOUNCE;
        }
        _levels.push_back(L);
    }
}

void GGNetScene::loadLevel(int index) {
    if (index < 0) index = 0;
    if (index >= (int)_levels.size()) index = 0;

    _currentLevel = index;
    _totalCoins = 0;
    _coinsCollected = 0;
    _playerVel = Vec2::ZERO;
    _gravDir = 1;
    _boostTimer = 0.0f;
    _onGround = false;

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            _activeGrid[r][c] = _levels[index].grid[r][c];
            if (_activeGrid[r][c] == SPAWN) {
                _playerPos = Vec2(c * TILE + 3.0f, r * TILE + 3.0f);
            } else if (_activeGrid[r][c] == COIN) {
                _totalCoins++;
            }
        }
    }
    updateHUD();
}

void GGNetScene::saveCustomLevel() {
    std::string path = FileUtils::getInstance()->getWritablePath() + "ggnet_custom_level.txt";
    std::ofstream out(path);
    if (!out) return;
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            out << _levels[_currentLevel].grid[r][c] << " ";
        }
        out << "\n";
    }
}

void GGNetScene::killPlayer() {
    _deaths++;
    loadLevel(_currentLevel);
}

bool GGNetScene::isLaserActive() const {
    return std::fmod(_globalTime, 2.4f) < 1.4f;
}

bool GGNetScene::checkOverlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) const {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

std::string GGNetScene::getBrushName(TileType brush) const {
    switch (brush) {
        case WALL: return "WALL";
        case SPIKE: return "SPIKE";
        case BOUNCE: return "BOUNCE";
        case LASER_H: return "LASER_H";
        case LASER_V: return "LASER_V";
        case BOOST_R: return "BOOST_R";
        case BOOST_L: return "BOOST_L";
        case GRAVITY: return "GRAVITY";
        case COIN: return "COIN";
        case GOAL: return "GOAL";
        default: return "EMPTY";
    }
}

void GGNetScene::update(float dt) {
    if (dt > 0.05f) dt = 0.05f;
    _globalTime += dt;

    if (_mode == MODE_PLAY) {
        float speed = 240.0f;
        if (_boostTimer > 0.0f) {
            _boostTimer -= dt;
            speed = 480.0f;
        }

        bool moveLeft = _keyLeft || _touchLeft;
        bool moveRight = _keyRight || _touchRight;
        bool doJump = _keyJump || _touchJump;

        float move = 0.0f;
        if (moveLeft) {
            move -= 1.0f;
            _facing = -1;
        }
        if (moveRight) {
            move += 1.0f;
            _facing = 1;
        }
        if (_boostTimer > 0.0f && move == 0.0f) {
            move = (float)_facing;
        }

        _playerVel.x = move * speed;

        if (doJump && _onGround) {
            _playerVel.y = 460.0f * _gravDir;
            _onGround = false;
        }

        _playerVel.y -= 1150.0f * _gravDir * dt;
        if (_playerVel.y > 750.0f) _playerVel.y = 750.0f;
        if (_playerVel.y < -750.0f) _playerVel.y = -750.0f;

        // Horizontal movement & collision
        _playerPos.x += _playerVel.x * dt;
        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                if (_activeGrid[r][c] == WALL) {
                    float tx = c * TILE, ty = r * TILE;
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx, ty, TILE, TILE)) {
                        if (_playerVel.x > 0) _playerPos.x = tx - _playerW;
                        else if (_playerVel.x < 0) _playerPos.x = tx + TILE;
                    }
                }
            }
        }

        // Vertical movement & collision
        _playerPos.y += _playerVel.y * dt;
        _onGround = false;
        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                if (_activeGrid[r][c] == WALL) {
                    float tx = c * TILE, ty = r * TILE;
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx, ty, TILE, TILE)) {
                        if (_playerVel.y < 0) {
                            _playerPos.y = ty + TILE;
                            _playerVel.y = 0;
                            if (_gravDir == 1) _onGround = true;
                        } else if (_playerVel.y > 0) {
                            _playerPos.y = ty - _playerH;
                            _playerVel.y = 0;
                            if (_gravDir == -1) _onGround = true;
                        }
                    }
                }
            }
        }

        // Traps, lasers & boosters
        bool laserOn = isLaserActive();
        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                int t = _activeGrid[r][c];
                if (t == EMPTY || t == WALL || t == SPAWN) continue;
                float tx = c * TILE, ty = r * TILE;

                if (t == SPIKE) {
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx + 6, ty, TILE - 12, TILE - 8)) {
                        killPlayer();
                        return;
                    }
                } else if (t == BOUNCE) {
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx, ty, TILE, TILE)) {
                        _playerVel.y = 680.0f * _gravDir;
                        _onGround = false;
                    }
                } else if (t == BOOST_R) {
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx, ty, TILE, TILE)) {
                        _boostTimer = 0.65f;
                        _facing = 1;
                        _playerVel.x = 520.0f;
                    }
                } else if (t == BOOST_L) {
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx, ty, TILE, TILE)) {
                        _boostTimer = 0.65f;
                        _facing = -1;
                        _playerVel.x = -520.0f;
                    }
                } else if (t == LASER_H) {
                    if (laserOn && checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx, ty + 11, TILE, 10)) {
                        killPlayer();
                        return;
                    }
                } else if (t == LASER_V) {
                    if (laserOn && checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx + 11, ty, 10, TILE)) {
                        killPlayer();
                        return;
                    }
                } else if (t == GRAVITY) {
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx + 4, ty + 4, TILE - 8, TILE - 8)) {
                        _gravDir *= -1;
                        _playerPos.y -= _gravDir * 14.0f;
                        _playerVel.y = 0;
                    }
                } else if (t == COIN) {
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx + 6, ty + 6, TILE - 12, TILE - 12)) {
                        _activeGrid[r][c] = EMPTY;
                        _coinsCollected++;
                        updateHUD();
                    }
                } else if (t == GOAL) {
                    if (checkOverlap(_playerPos.x, _playerPos.y, _playerW, _playerH, tx + 4, ty + 4, TILE - 8, TILE - 8)) {
                        loadLevel(_currentLevel + 1);
                        return;
                    }
                }
            }
        }
    }

    drawWorld();
    if (_mode == MODE_PLAY) {
        _catDrawNode->setVisible(true);
        drawWhiteCat();
    } else {
        _catDrawNode->setVisible(false);
    }
}

void GGNetScene::drawWorld() {
    _mapDrawNode->clear();
    bool laserOn = isLaserActive();
    int (*grid)[COLS] = (_mode == MODE_EDITOR) ? _levels[_currentLevel].grid : _activeGrid;

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            int t = grid[r][c];
            Vec2 origin(c * TILE, r * TILE);
            Vec2 dest((c + 1) * TILE, (r + 1) * TILE);

            if (_mode == MODE_EDITOR) {
                _mapDrawNode->drawRect(origin, dest, Color4F(0.2f, 0.25f, 0.4f, 0.45f));
            }

            if (t == WALL) {
                _mapDrawNode->drawSolidRect(origin, dest, Color4F(0.27f, 0.33f, 0.47f, 1.0f));
                _mapDrawNode->drawRect(origin, dest, Color4F(0.45f, 0.55f, 0.72f, 1.0f));
            } else if (t == SPIKE) {
                Vec2 p1(origin.x + 2, origin.y);
                Vec2 p2(dest.x - 2, origin.y);
                Vec2 p3(origin.x + TILE * 0.5f, dest.y - 4);
                _mapDrawNode->drawTriangle(p1, p2, p3, Color4F(0.92f, 0.22f, 0.28f, 1.0f));
            } else if (t == BOUNCE) {
                _mapDrawNode->drawSolidRect(origin, Vec2(dest.x, origin.y + 10), Color4F(1.0f, 0.78f, 0.12f, 1.0f));
            } else if (t == BOOST_R || t == BOOST_L) {
                _mapDrawNode->drawSolidRect(origin, Vec2(dest.x, origin.y + 8), Color4F(0.0f, 0.88f, 0.96f, 1.0f));
                float dir = (t == BOOST_R) ? 1.0f : -1.0f;
                Vec2 center(origin.x + TILE * 0.5f, origin.y + 14);
                _mapDrawNode->drawLine(Vec2(center.x - 6 * dir, center.y + 4), Vec2(center.x + 6 * dir, center.y), Color4F::WHITE);
                _mapDrawNode->drawLine(Vec2(center.x - 6 * dir, center.y - 4), Vec2(center.x + 6 * dir, center.y), Color4F::WHITE);
            } else if (t == LASER_H) {
                _mapDrawNode->drawSolidRect(Vec2(origin.x, origin.y + 10), Vec2(origin.x + 4, origin.y + 22), Color4F(0.65f, 0.15f, 0.15f, 1.0f));
                _mapDrawNode->drawSolidRect(Vec2(dest.x - 4, origin.y + 10), Vec2(dest.x, origin.y + 22), Color4F(0.65f, 0.15f, 0.15f, 1.0f));
                if (laserOn) {
                    _mapDrawNode->drawSolidRect(Vec2(origin.x + 4, origin.y + 12), Vec2(dest.x - 4, origin.y + 20), Color4F(1.0f, 0.12f, 0.12f, 0.95f));
                    _mapDrawNode->drawLine(Vec2(origin.x + 4, origin.y + 16), Vec2(dest.x - 4, origin.y + 16), Color4F(1.0f, 0.85f, 0.85f, 1.0f));
                }
            } else if (t == LASER_V) {
                _mapDrawNode->drawSolidRect(Vec2(origin.x + 10, origin.y), Vec2(origin.x + 22, origin.y + 4), Color4F(0.65f, 0.15f, 0.15f, 1.0f));
                _mapDrawNode->drawSolidRect(Vec2(origin.x + 10, dest.y - 4), Vec2(origin.x + 22, dest.y), Color4F(0.65f, 0.15f, 0.15f, 1.0f));
                if (laserOn) {
                    _mapDrawNode->drawSolidRect(Vec2(origin.x + 12, origin.y + 4), Vec2(origin.x + 20, dest.y - 4), Color4F(1.0f, 0.12f, 0.12f, 0.95f));
                    _mapDrawNode->drawLine(Vec2(origin.x + 16, origin.y + 4), Vec2(origin.x + 16, dest.y - 4), Color4F(1.0f, 0.85f, 0.85f, 1.0f));
                }
            } else if (t == GRAVITY) {
                _mapDrawNode->drawSolidCircle(Vec2(origin.x + 16, origin.y + 16), 10.0f, 0, 16, Color4F(0.75f, 0.32f, 1.0f, 1.0f));
            } else if (t == COIN) {
                _mapDrawNode->drawSolidCircle(Vec2(origin.x + 16, origin.y + 16), 7.0f, 0, 16, Color4F(1.0f, 0.84f, 0.0f, 1.0f));
            } else if (t == GOAL) {
                _mapDrawNode->drawSolidRect(Vec2(origin.x + 4, origin.y + 2), Vec2(dest.x - 4, dest.y - 2), Color4F(0.2f, 0.92f, 0.45f, 1.0f));
            } else if (t == SPAWN && _mode == MODE_EDITOR) {
                _mapDrawNode->drawSolidRect(Vec2(origin.x + 4, origin.y + 4), Vec2(dest.x - 4, dest.y - 4), Color4F(1.0f, 1.0f, 1.0f, 0.8f));
            }
        }
    }
}

void GGNetScene::drawWhiteCat() {
    _catDrawNode->clear();
    float x = _playerPos.x;
    float y = _playerPos.y;
    float w = _playerW;
    float h = _playerH;

    if (_boostTimer > 0.0f) {
        _catDrawNode->drawSolidRect(Vec2(x - 4, y - 4), Vec2(x + w + 4, y + h + 4), Color4F(0.0f, 0.9f, 1.0f, 0.45f));
    }

    // White cat ears (AWP | PAW style)
    _catDrawNode->drawTriangle(Vec2(x + 2, y + h), Vec2(x + 10, y + h), Vec2(x + 5, y + h + 8), Color4F::WHITE);
    _catDrawNode->drawTriangle(Vec2(x + w - 10, y + h), Vec2(x + w - 2, y + h), Vec2(x + w - 5, y + h + 8), Color4F::WHITE);

    // Pink inner ears
    _catDrawNode->drawTriangle(Vec2(x + 4, y + h), Vec2(x + 8, y + h), Vec2(x + 5, y + h + 5), Color4F(1.0f, 0.6f, 0.72f, 1.0f));
    _catDrawNode->drawTriangle(Vec2(x + w - 8, y + h), Vec2(x + w - 4, y + h), Vec2(x + w - 5, y + h + 5), Color4F(1.0f, 0.6f, 0.72f, 1.0f));

    // White face & dark outline
    _catDrawNode->drawSolidRect(Vec2(x, y), Vec2(x + w, y + h), Color4F::WHITE);
    _catDrawNode->drawRect(Vec2(x, y), Vec2(x + w, y + h), Color4F(0.1f, 0.1f, 0.15f, 1.0f));

    float eyeShift = (_facing > 0) ? 2.0f : -2.0f;

    // Eyes
    Vec2 lEyeOrigin(x + 5 + eyeShift, y + 13);
    Vec2 lEyeDest(x + 10 + eyeShift, y + 19);
    Vec2 rEyeOrigin(x + w - 10 + eyeShift, y + 13);
    Vec2 rEyeDest(x + w - 5 + eyeShift, y + 19);

    _catDrawNode->drawSolidRect(lEyeOrigin, lEyeDest, Color4F(0.08f, 0.08f, 0.12f, 1.0f));
    _catDrawNode->drawSolidRect(rEyeOrigin, rEyeDest, Color4F(0.08f, 0.08f, 0.12f, 1.0f));

    // Eye highlights
    _catDrawNode->drawPoint(Vec2(lEyeOrigin.x + 1.5f, lEyeDest.y - 1.5f), 2.0f, Color4F::WHITE);
    _catDrawNode->drawPoint(Vec2(rEyeOrigin.x + 1.5f, rEyeDest.y - 1.5f), 2.0f, Color4F::WHITE);

    // Pink nose & :3 mouth
    float mx = x + w * 0.5f + eyeShift;
    _catDrawNode->drawSolidRect(Vec2(mx - 2, y + 9), Vec2(mx + 2, y + 12), Color4F(1.0f, 0.48f, 0.65f, 1.0f));

    Color4F lineCol(0.12f, 0.12f, 0.18f, 1.0f);
    _catDrawNode->drawLine(Vec2(mx - 4, y + 7), Vec2(mx - 2, y + 5), lineCol);
    _catDrawNode->drawLine(Vec2(mx - 2, y + 5), Vec2(mx, y + 7), lineCol);
    _catDrawNode->drawLine(Vec2(mx, y + 7), Vec2(mx + 2, y + 5), lineCol);
    _catDrawNode->drawLine(Vec2(mx + 2, y + 5), Vec2(mx + 4, y + 7), lineCol);

    // Whiskers
    _catDrawNode->drawLine(Vec2(x - 4, y + 12), Vec2(x + 2, y + 11), lineCol);
    _catDrawNode->drawLine(Vec2(x - 4, y + 8), Vec2(x + 2, y + 9), lineCol);
    _catDrawNode->drawLine(Vec2(x + w - 2, y + 11), Vec2(x + w + 4, y + 12), lineCol);
    _catDrawNode->drawLine(Vec2(x + w - 2, y + 9), Vec2(x + w + 4, y + 8), lineCol);
}

void GGNetScene::drawTouchUI() {
    _uiDrawNode->clear();
    _btnLabelsNode->removeAllChildren();

    for (const auto& btn : _buttons) {
        if (btn.playOnly && _mode != MODE_PLAY) continue;
        if (btn.editorOnly && _mode != MODE_EDITOR) continue;

        bool isPressed = false;
        for (const auto& kv : _activeTouches) {
            if (kv.second == btn.action) {
                isPressed = true;
                break;
            }
        }

        Color4F fillCol(0.15f, 0.22f, 0.36f, 0.65f);
        Color4F borderCol(0.45f, 0.72f, 1.0f, 0.85f);

        if (btn.action == ACT_EDITOR && _mode == MODE_EDITOR) {
            fillCol = Color4F(0.18f, 0.58f, 0.32f, 0.85f);
        } else if (btn.action == ACT_ERASE_TOGGLE && _touchEraseMode) {
            fillCol = Color4F(0.75f, 0.2f, 0.25f, 0.85f);
        } else if (isPressed) {
            fillCol = Color4F(0.32f, 0.55f, 0.85f, 0.88f);
        }

        Vec2 origin = btn.bounds.origin;
        Vec2 dest(btn.bounds.getMaxX(), btn.bounds.getMaxY());
        _uiDrawNode->drawSolidRect(origin, dest, fillCol);
        _uiDrawNode->drawRect(origin, dest, borderCol);

        std::string text = btn.label;
        if (btn.action == ACT_EDITOR) {
            text = (_mode == MODE_EDITOR) ? "PLAY MODE" : "EDITOR";
        } else if (btn.action == ACT_BRUSH_NEXT) {
            text = "TILE: " + getBrushName(_selectedBrush);
        } else if (btn.action == ACT_ERASE_TOGGLE) {
            text = _touchEraseMode ? "MODE: ERASE" : "MODE: DRAW";
        }

        auto lbl = Label::createWithSystemFont(text, "Arial", 16);
        lbl->setPosition(Vec2(btn.bounds.getMidX(), btn.bounds.getMidY()));
        lbl->setTextColor(Color4B::WHITE);
        _btnLabelsNode->addChild(lbl);
    }
}

void GGNetScene::updateHUD() {
    if (_mode == MODE_PLAY) {
        _hudLabel->setString(
            "GGNet | Level " + std::to_string(_currentLevel + 1) + "/22 | Coins: " +
            std::to_string(_coinsCollected) + "/" + std::to_string(_totalCoins) +
            " | Deaths: " + std::to_string(_deaths)
        );
    } else {
        _hudLabel->setString(
            "GGNet [EDITOR] | Level " + std::to_string(_currentLevel + 1) +
            " | Brush: " + getBrushName(_selectedBrush) +
            (_touchEraseMode ? " (ERASE)" : " (DRAW)")
        );
    }
    drawTouchUI();
}

void GGNetScene::syncTouchMovementFlags() {
    _touchLeft = false;
    _touchRight = false;
    _touchJump = false;
    for (const auto& kv : _activeTouches) {
        if (kv.second == ACT_LEFT) _touchLeft = true;
        if (kv.second == ACT_RIGHT) _touchRight = true;
        if (kv.second == ACT_JUMP) _touchJump = true;
    }
}

void GGNetScene::triggerSingleButtonAction(TouchAction action) {
    if (action == ACT_RESTART) {
        loadLevel(_currentLevel);
    } else if (action == ACT_NEXT_LVL) {
        loadLevel((_currentLevel + 1) % (int)_levels.size());
    } else if (action == ACT_PREV_LVL) {
        loadLevel((_currentLevel - 1 + (int)_levels.size()) % (int)_levels.size());
    } else if (action == ACT_EDITOR) {
        if (_mode == MODE_PLAY) {
            _mode = MODE_EDITOR;
        } else {
            _mode = MODE_PLAY;
            loadLevel(_currentLevel);
        }
        updateHUD();
    } else if (action == ACT_BRUSH_NEXT) {
        int next = ((int)_selectedBrush) + 1;
        if (next > (int)GOAL) next = (int)WALL;
        _selectedBrush = (TileType)next;
        _touchEraseMode = false;
        updateHUD();
    } else if (action == ACT_ERASE_TOGGLE) {
        _touchEraseMode = !_touchEraseMode;
        updateHUD();
    } else if (action == ACT_SAVE) {
        saveCustomLevel();
        _hudLabel->setString("GGNet [EDITOR] | Level Saved to Storage!");
    }
}

bool GGNetScene::onTouchBegan(Touch* touch, Event* event) {
    Vec2 loc = touch->getLocation();
    int tid = touch->getID();

    for (const auto& btn : _buttons) {
        if (btn.playOnly && _mode != MODE_PLAY) continue;
        if (btn.editorOnly && _mode != MODE_EDITOR) continue;

        if (btn.bounds.containsPoint(loc)) {
            _activeTouches[tid] = btn.action;
            syncTouchMovementFlags();
            triggerSingleButtonAction(btn.action);
            drawTouchUI();
            return true;
        }
    }

    // Touch grid painting in Editor Mode
    if (_mode == MODE_EDITOR) {
        _paintTouchId = tid;
        handleEditorPaint(loc, _touchEraseMode);
        return true;
    }

    return true;
}

void GGNetScene::onTouchMoved(Touch* touch, Event* event) {
    Vec2 loc = touch->getLocation();
    int tid = touch->getID();

    if (_mode == MODE_EDITOR && tid == _paintTouchId) {
        handleEditorPaint(loc, _touchEraseMode);
        return;
    }

    // Allow sliding thumb between Left and Right movement buttons smoothly
    auto it = _activeTouches.find(tid);
    if (it != _activeTouches.end()) {
        if (it->second == ACT_LEFT || it->second == ACT_RIGHT) {
            TouchAction newAct = ACT_NONE;
            for (const auto& btn : _buttons) {
                if ((btn.action == ACT_LEFT || btn.action == ACT_RIGHT) && btn.bounds.containsPoint(loc)) {
                    newAct = btn.action;
                    break;
                }
            }
            it->second = newAct;
            syncTouchMovementFlags();
            drawTouchUI();
        }
    }
}

void GGNetScene::onTouchEnded(Touch* touch, Event* event) {
    int tid = touch->getID();
    if (tid == _paintTouchId) {
        _paintTouchId = -1;
    }
    _activeTouches.erase(tid);
    syncTouchMovementFlags();
    drawTouchUI();
}

void GGNetScene::onTouchCancelled(Touch* touch, Event* event) {
    onTouchEnded(touch, event);
}

void GGNetScene::onKeyPressed(EventKeyboard::KeyCode keyCode, Event* event) {
    if (keyCode == EventKeyboard::KeyCode::KEY_A || keyCode == EventKeyboard::KeyCode::KEY_LEFT_ARROW) _keyLeft = true;
    if (keyCode == EventKeyboard::KeyCode::KEY_D || keyCode == EventKeyboard::KeyCode::KEY_RIGHT_ARROW) _keyRight = true;
    if (keyCode == EventKeyboard::KeyCode::KEY_W || keyCode == EventKeyboard::KeyCode::KEY_UP_ARROW || keyCode == EventKeyboard::KeyCode::KEY_SPACE) _keyJump = true;

    if (keyCode == EventKeyboard::KeyCode::KEY_R) loadLevel(_currentLevel);
    if (keyCode == EventKeyboard::KeyCode::KEY_N) loadLevel((_currentLevel + 1) % (int)_levels.size());
    if (keyCode == EventKeyboard::KeyCode::KEY_P) loadLevel((_currentLevel - 1 + (int)_levels.size()) % (int)_levels.size());

    if (keyCode == EventKeyboard::KeyCode::KEY_E) {
        triggerSingleButtonAction(ACT_EDITOR);
    }

    if (_mode == MODE_EDITOR) {
        if (keyCode == EventKeyboard::KeyCode::KEY_1) _selectedBrush = WALL;
        if (keyCode == EventKeyboard::KeyCode::KEY_2) _selectedBrush = SPIKE;
        if (keyCode == EventKeyboard::KeyCode::KEY_3) _selectedBrush = BOUNCE;
        if (keyCode == EventKeyboard::KeyCode::KEY_4) _selectedBrush = LASER_H;
        if (keyCode == EventKeyboard::KeyCode::KEY_5) _selectedBrush = LASER_V;
        if (keyCode == EventKeyboard::KeyCode::KEY_6) _selectedBrush = BOOST_R;
        if (keyCode == EventKeyboard::KeyCode::KEY_7) _selectedBrush = BOOST_L;
        if (keyCode == EventKeyboard::KeyCode::KEY_8) _selectedBrush = GRAVITY;
        if (keyCode == EventKeyboard::KeyCode::KEY_9) _selectedBrush = COIN;
        if (keyCode == EventKeyboard::KeyCode::KEY_0) _selectedBrush = GOAL;
        if (keyCode == EventKeyboard::KeyCode::KEY_S) saveCustomLevel();
        updateHUD();
    }
}

void GGNetScene::onKeyReleased(EventKeyboard::KeyCode keyCode, Event* event) {
    if (keyCode == EventKeyboard::KeyCode::KEY_A || keyCode == EventKeyboard::KeyCode::KEY_LEFT_ARROW) _keyLeft = false;
    if (keyCode == EventKeyboard::KeyCode::KEY_D || keyCode == EventKeyboard::KeyCode::KEY_RIGHT_ARROW) _keyRight = false;
    if (keyCode == EventKeyboard::KeyCode::KEY_W || keyCode == EventKeyboard::KeyCode::KEY_UP_ARROW || keyCode == EventKeyboard::KeyCode::KEY_SPACE) _keyJump = false;
}

void GGNetScene::handleEditorPaint(const Vec2& location, bool erase) {
    int c = (int)(location.x / TILE);
    int r = (int)(location.y / TILE);
    if (r > 0 && r < ROWS - 1 && c > 0 && c < COLS - 1) {
        _levels[_currentLevel].grid[r][c] = erase ? EMPTY : _selectedBrush;
    }
}

void GGNetScene::onMouseDown(Event* event) {
    if (_mode != MODE_EDITOR) return;
    auto mouseEvent = static_cast<EventMouse*>(event);
    Vec2 pos(mouseEvent->getCursorX(), mouseEvent->getCursorY());
    for (const auto& btn : _buttons) {
        if (btn.bounds.containsPoint(pos)) return;
    }
    bool erase = (mouseEvent->getMouseButton() == EventMouse::MouseButton::BUTTON_RIGHT);
    handleEditorPaint(pos, erase);
}

void GGNetScene::onMouseMove(Event* event) {
    if (_mode != MODE_EDITOR) return;
    auto mouseEvent = static_cast<EventMouse*>(event);
    Vec2 pos(mouseEvent->getCursorX(), mouseEvent->getCursorY());
    for (const auto& btn : _buttons) {
        if (btn.bounds.containsPoint(pos)) return;
    }
    if (mouseEvent->getMouseButton() == EventMouse::MouseButton::BUTTON_LEFT) {
        handleEditorPaint(pos, false);
    } else if (mouseEvent->getMouseButton() == EventMouse::MouseButton::BUTTON_RIGHT) {
        handleEditorPaint(pos, true);
    }
}
