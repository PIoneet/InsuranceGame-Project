#pragma once
#include "ClientState.h"
#include "NetworkClient.h"

class LobbyScreen
{
public:
    LobbyScreen(ClientState* state, NetworkClient* net);
    void DrawImagePreview();
    void Render();

private:
    ClientState* m_state;
    NetworkClient* m_net;

    // 입력 버퍼
    char m_serverIP[64] = "127.0.0.1";
    char m_companyName[32] = "";
    char m_ceoName[32] = "";   // V1: 대표자명
    std::string m_statusMsg;
};