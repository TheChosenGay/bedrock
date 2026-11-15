#include <bedrock.h>

class Game : public brk::Application {
public:
    Game();
    virtual ~Game();
};


Game::Game() {
    
}

Game::~Game() {
    
}

// 创建应用
BRK_CREATE_APPLICATION(Game)