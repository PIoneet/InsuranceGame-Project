#pragma once
#include "ClientState.h"

class PublicDataScreen
{
public:
    PublicDataScreen(ClientState* state);
    void Render();

private:
    ClientState* m_state;
    void DrawKospiChart();      // 주가/금리 차트
    void DrawAccidentData();    // 사고자료 표/그래프 (V1: 위험률 테이블 대체)
    void DrawInsuranceInfo();   // 보험금 정보
};