#pragma once
#include "GameTypes.h"
#include "RiskTable.h"
#include <vector>
#include <random>
#include <functional>

// ============================================================
//  핵심 게임 로직 (V1)
// ============================================================

// ── 회사 입력값 + 지수 묶음 (V1) ───────────────────────────
struct CompanyData
{
    int    id;

    // 성별/연령대별 위험보험료 [성별 0=남,1=여][연령대 0~5]
    double netPremium[2][6];
    double grossPremium[2][6];  // 영업보험료 = 위험보험료 × (1 + 사업비율)

    // 사업비 구조
    double expenseRatio;        // 사업비율
    double commissionRatio;     // 수수료율 (사업비 대비)
    double advertisingRatio;    // 광고비율 (사업비 대비)

    // 투자
    double stockRatio;

    // 연령대/성별별 지수 [성별][연령대]
    // 매력도 계산 시 연령대/성별별로 다르게 적용
    double priceIndex[2][6];      // 평균영업보험료 / 회사영업보험료
    double commissionIndex;       // 회사수수료율 / 평균수수료율
    double adIndex;               // 회사광고비율 / 평균광고비율
};

// ── 매력도 계산 함수 타입 (교체 가능한 모듈) ───────────────
using AttractivenessFunc = std::function<double(
    const Consumer&, const CompanyData&, std::mt19937&)>;

// ============================================================
class GameLogic
{
public:
    GameLogic();

    void SetAttractivenessFunc(AttractivenessFunc func);

    // 사고계수 설정 (서버 UI에서 런타임 조정)
    void SetAccidentCoeff(double coeff) { m_accidentCoeff = coeff; }
    double GetAccidentCoeff() const { return m_accidentCoeff; }

    // ── 계약자 10만명 생성 (매 라운드 초기화) ──────────────
    std::vector<Consumer> GenerateConsumers();

    // ── 회사 지수 계산 (연령대/성별별 PI 포함) ─────────────
    void CalcCompanyIndices(std::vector<CompanyData>& companies);

    // ── 영업보험료 자동 계산 ───────────────────────────────
    // grossPremium[g][a] = netPremium[g][a] × (1 + expenseRatio)
    void CalcGrossPremium(CompanyData& company);

    // ── 계약자별 회사 선택 시뮬레이션 ──────────────────────
    // 연령대/성별별로 다른 PI 적용
    void SimulateConsumerChoice(std::vector<Consumer>& consumers,
        std::vector<CompanyData>& companies);

    // ── 사고 발생 판정 ──────────────────────────────────────
    void SimulateAccidents(std::vector<Consumer>& consumers);

    // ── 손익 계산 (V1) ──────────────────────────────────────
    RoundResult CalcRoundResult(
        int companyId,
        const CompanyData& input,
        const std::vector<Consumer>& consumers,
        double currentCapital,
        double stockReturnRate,
        double bondRate,
        int roundNumber);

    // ── 최종 순위 결정 ──────────────────────────────────────
    void AssignRanks(std::vector<RoundResult>& results);

private:
    std::mt19937       m_rng;
    AttractivenessFunc m_attrFunc;
    double             m_accidentCoeff;  // 사고계수 (서버 UI에서 조정)

    // ── 기본 매력도 공식 ────────────────────────────────────
    // (RAND × 가격민감도 × PI[g][a]) + (RAND × 브랜드민감도 × AI) + (RAND × XI)
    double DefaultAttractiveness(const Consumer& c,
        const CompanyData& co,
        std::mt19937& rng);

    // ── 계약자 분포 (10만명 = 2000명 × 50) ─────────────────
    // [성별 0=남,1=여][연령대 0~5]
    static constexpr int CONSUMER_DIST[2][6] = {
        { 172 * 50, 176 * 50, 198 * 50, 201 * 50, 148 * 50, 105 * 50 },  // 남자
        { 150 * 50, 159 * 50, 188 * 50, 199 * 50, 153 * 50, 151 * 50 }   // 여자
    };
    static constexpr int AGE_GROUPS[6] = { 20, 30, 40, 50, 60, 70 };

    // 흡연 확률 [성별][연령대]
    static constexpr double SMOKER_PROB[2][6] = {
        { 0.349, 0.399, 0.441, 0.406, 0.267, 0.147 },
        { 0.109, 0.083, 0.087, 0.050, 0.036, 0.011 }
    };

    // 고혈압 확률 [성별][연령대]
    static constexpr double HYPER_PROB[2][6] = {
        { 0.0,   0.171, 0.291, 0.402, 0.475, 0.651 },
        { 0.0,   0.058, 0.119, 0.291, 0.446, 0.737 }
    };
};