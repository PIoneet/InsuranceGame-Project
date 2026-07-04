#pragma once
#include "ClientState.h"
#include "NetworkClient.h"

class InputScreen
{
public:
    InputScreen(ClientState* state, NetworkClient* net);
    void Render();
    void ResetForNewRound();

private:
    ClientState* m_state;
    NetworkClient* m_net;

    // 성별/연령대별 위험보험료 [성별 0=남,1=여][연령대 0~5]
    // 키보드로 직접 입력 (정수, 원 단위)
    int m_netPremium[2][6] = {
        { 0, 0, 0, 0, 0, 0 },  // 남자
        { 0, 0, 0, 0, 0, 0 }   // 여자
    };

    // 사업비 구조 (0~100 정수 입력, 내부적으로 /100 변환)
    int m_expenseRatio = 20;  // 사업비율 20%
    int m_commissionRatio = 50;  // 수수료율 (사업비 대비 50%)
    int m_advertisingRatio = 30;  // 광고비율 (사업비 대비 30%)

    // 투자 비중 (0~100 정수 입력)
    int m_stockRatio = 50;  // 주식 50%

    // 영업보험료 자동 계산 결과 (표시용)
    // grossPremium[g][a] = netPremium[g][a] * (1 + expenseRatio/100)
    double m_grossPremium[2][6] = {};

    void CalcGrossPremium();
    void DrawPremiumTable();    // 위험보험료 입력 표
    void DrawGrossTable();      // 영업보험료 자동 계산 표
    void DrawOtherInputs();     // 사업비율/수수료율/광고비율/주식비중
};