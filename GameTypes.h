#pragma once
#include <string>
#include <vector>
#include <array>
#include "GameConstants.h"

// ============================================================
//  핵심 데이터 구조체 정의 (V1)
// ============================================================

// ── 계약자 1명 ─────────────────────────────────────────────
struct Consumer
{
    int    id;
    char   gender;          // 'M' or 'F'
    int    ageGroup;        // 20, 30, 40, 50, 60, 70
    bool   smoker;
    bool   hypertension;
    double mortalityRate;   // 위험률 (소수)

    int    chosenCompany;   // 이번 라운드 선택한 회사 ID (-1 = 미선택)
    bool   accident;        // 이번 라운드 사고 발생 여부
};

// ── 플레이어 1라운드 입력값 (V1) ───────────────────────────
struct PlayerInput
{
    int    playerId;
    int    roundNumber;

    // 성별/연령대별 위험보험료 [성별 0=남,1=여][연령대 0=20대..5=70대]
    double netPremium[2][6];    // 위험보험료 (순보험료)

    // 사업비 구조
    double expenseRatio;        // 사업비율 (0.0~1.0)
    double commissionRatio;     // 수수료율 (사업비 대비, 0.0~1.0)
    double advertisingRatio;    // 광고비율 (사업비 대비, 0.0~1.0)

    // 투자
    double stockRatio;          // 주식 투자 비중 (0.0~1.0)

    // 자동 계산 (영업보험료)
    // grossPremium[g][a] = netPremium[g][a] * (1 + expenseRatio)
    double grossPremium[2][6];  // 영업보험료
};

// ── 연령대/성별별 계약자 및 사고 현황 ─────────────────────
struct AgeGenderStat
{
    int    policyholderCount;   // 계약자 수
    double premiumIncome;       // 보험료 수입 = 계약자수 × 영업보험료
    double claimsPaid;          // 지급보험금 = 사고건수 × 1천만
    double underwritingProfit;  // 위험률차 손익 = 보험료 - 보험금
    int    accidentCount;       // 사고 건수
    double grossPremiumPerPerson; 
};

// ── 1라운드 회사별 결과 (V1) ───────────────────────────────
struct RoundResult
{
    int    companyId;
    int    roundNumber;

    // 연령대/성별별 상세 현황 [성별 0=남,1=여][연령대 0=20대..5=70대]
    AgeGenderStat stats[2][6];

    // 위험률차 손익
    double underwritingProfitMale;    // P1 (남자 합계)
    double underwritingProfitFemale;  // P2 (여자 합계)
    double underwritingProfitTotal;   // P1 + P2

    // 사업비차 손익
    double expectedExpense;     // 예정사업비 A = 위험보험료총합 × 사업비율
    double actualCommission;    // 실제수수료 B = 수수료율 × A
    double actualAdvertising;   // 실제광고비 C = 광고비율 × A
    double expenseProfit;       // 사업비차 손익 P3 = A - B - C

    // 투자손익
    double stockReturn;         // 주식 투자수익 D
    double bondReturn;          // 채권 투자수익 E
    double investmentReturn;    // P4 = D + E

    // 최종
    double totalProfit;         // P1+P2+P3+P4
    double capital;             // 누적 자본금
    int    rank;
};

// ── 플레이어 전체 게임 상태 ────────────────────────────────
struct PlayerState
{
    int         playerId;
    std::string companyName;
    std::string ceoName;        // 대표자명 (V1 추가)
    bool        isReady;
    bool        hasSubmitted;
    double      cumulativeCapital;
    std::vector<RoundResult> roundHistory;
    PlayerInput lastInput;
};

// ── 투자 날짜 및 주가 정보 ─────────────────────────────────
struct InvestmentDate
{
    std::string baseDate;
    std::string endDate;

    double baseDateKospi;
    double endDateKospi;
    double stockReturnRate;
    double bondRate;

    std::vector<std::string> historyDates;
    std::vector<double>      historyKospi;
    std::vector<double>      historyBondRate;
};

// ── 사고자료 데이터 (5년치) ────────────────────────────────
// 플레이어에게 제공하는 공개 데이터
struct AccidentData
{
    // [성별 0=남,1=여][연령대 0=20대..5=70대][연도 0=2020..4=2024]
    int    policyCount[2][6][5];    // 보유계약수
    int    accidentCount[2][6][5];  // 사고건수
    double incidenceRate[2][6][5];  // 조발생률 = 사고건수/보유계약수
};

// ── 게임 전체 상태 ─────────────────────────────────────────
struct GameState
{
    int    currentRound;
    bool   gameStarted;
    bool   gameOver;

    InvestmentDate investDate;
    AccidentData   accidentData;    // V1 추가

    std::vector<PlayerState> players;
    std::vector<Consumer>    consumers;

    int    submittedCount;
};
