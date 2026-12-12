#include <bedrock.h>
#include <entry_point.h>

class Game : public brk::Application {
public:
    Game();
    virtual ~Game();
};


Game::Game() {
    BRK_CLIENT_INFO("Game");
}

Game::~Game() {
    BRK_CLIENT_INFO("Game Over");
    
}

// 创建应用
BRK_CREATE_APPLICATION(Game)
