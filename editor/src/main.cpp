#include <iostream>
#include <bedrock.h>

class Editor : public brk::Application {
public:
    Editor();
    virtual ~Editor();
};

Editor::Editor() {
    
}

Editor::~Editor() {
    
}

BRK_CREATE_APPLICATION(Editor);
