#pragma once
#include "ClientState.h"

class GameOverScreen
{
public:
    GameOverScreen(ClientState* state);
    void Render();
private:
    ClientState* m_state;
};
