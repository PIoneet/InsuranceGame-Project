#pragma once
#include "ClientState.h"

class ResultScreen
{
public:
    ResultScreen(ClientState* state);
    void Render();       // 공개 결과
    void RenderPrivate();// 개인 전용 결과

private:
    ClientState* m_state;
    void DrawPublicResult();
    void DrawPrivateResult();
    void DrawCapitalHistory();
    static char* FmtBillion(double val, char* buf, int sz);
};
