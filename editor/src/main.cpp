#include <bedrock.h>
#include <entry_point.h>
#include "viewport_layer.h"


class Editor : public brk::Application {
public:
    Editor();
    virtual ~Editor();
};

Editor::Editor() {
    m_layerStack.PushLayer(new ViewportLayer());
}

Editor::~Editor() {
    
}

BRK_CREATE_APPLICATION(Editor);
