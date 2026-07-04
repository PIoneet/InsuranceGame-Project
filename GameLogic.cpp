#include "GameLogic.h"
#include "GameConstants.h"
#include "RiskTable.h"
#include <algorithm>
#include <numeric>
#include <ctime>

GameLogic::GameLogic()
    : m_rng(static_cast<unsigned>(std::time(nullptr)))
    , m_accidentCoeff(GameConst::DEFAULT_ACCIDENT_COEFF)
{
    m_attrFunc = [this](const Consumer& c, const CompanyData& co, std::mt19937& rng) {
        return DefaultAttractiveness(c, co, rng);
        };
}

void GameLogic::SetAttractivenessFunc(AttractivenessFunc func)
{
    m_attrFunc = func;
}

// ── 영업보험료 자동 계산 ──────────────────────────────────────
void GameLogic::CalcGrossPremium(CompanyData& company)
{
    for (int g = 0; g < 2; g++)
        for (int a = 0; a < 6; a++)
            company.grossPremium[g][a] =
            company.netPremium[g][a] * (1.0 + company.expenseRatio);
}

// ── 계약자 10만명 생성 ────────────────────────────────────────
std::vector<Consumer> GameLogic::GenerateConsumers()
{
    std::vector<Consumer> consumers;
    consumers.reserve(GameConst::CONSUMER_COUNT);

    std::uniform_real_distribution<double> dist(0.0, 1.0);

    int id = 1;
    for (int g = 0; g < 2; g++) {
        for (int a = 0; a < 6; a++) {
            int count = CONSUMER_DIST[g][a];
            for (int i = 0; i < count; i++) {
                Consumer c;
                c.id = id++;
                c.gender = (g == 0) ? 'M' : 'F';
                c.ageGroup = AGE_GROUPS[a];
                c.smoker = (dist(m_rng) < SMOKER_PROB[g][a]);
                c.hypertension = (dist(m_rng) < HYPER_PROB[g][a]);
                c.mortalityRate = RiskTable::GetMortalityRate(
                    c.gender, c.ageGroup, c.smoker, c.hypertension);
                c.chosenCompany = -1;
                c.accident = false;
                consumers.push_back(c);
            }
        }
    }
    return consumers;
}

// ── 회사 지수 계산 (연령대/성별별 PI) ─────────────────────────
void GameLogic::CalcCompanyIndices(std::vector<CompanyData>& companies)
{
    if (companies.empty()) return;

    // 영업보험료 먼저 계산
    for (auto& co : companies)
        CalcGrossPremium(co);

    // 연령대/성별별 평균 영업보험료 계산
    double avgGross[2][6] = {};
    for (int g = 0; g < 2; g++) {
        for (int a = 0; a < 6; a++) {
            double sum = 0.0;
            for (const auto& co : companies)
                sum += co.grossPremium[g][a];
            avgGross[g][a] = sum / companies.size();
        }
    }

    // 수수료율/광고비율 평균
    double avgComm = 0.0, avgAd = 0.0;
    for (const auto& co : companies) {
        avgComm += co.commissionRatio;
        avgAd += co.advertisingRatio;
    }
    avgComm /= companies.size();
    avgAd /= companies.size();

    // 지수 계산
    for (auto& co : companies) {
        // PI: 연령대/성별별로 다르게 계산
        for (int g = 0; g < 2; g++)
            for (int a = 0; a < 6; a++)
                co.priceIndex[g][a] = (co.grossPremium[g][a] > 0)
                ? avgGross[g][a] / co.grossPremium[g][a] : 0.0;

        // XI, AI: 전체 평균 대비
        co.commissionIndex = (avgComm > 0)
            ? co.commissionRatio / avgComm : 0.0;
        co.adIndex = (avgAd > 0)
            ? co.advertisingRatio / avgAd : 0.0;
    }
}

// ── 기본 매력도 공식 ──────────────────────────────────────────
// (RAND × 가격민감도 × PI[g][a]) + (RAND × 브랜드민감도 × AI) + (RAND × XI)
double GameLogic::DefaultAttractiveness(const Consumer& c,
    const CompanyData& co,
    std::mt19937& rng)
{
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    int gIdx = (c.gender == 'M') ? 0 : 1;
    int aIdx = RiskTable::AgeGroupToIndex(c.ageGroup);

    double priceSens = RiskTable::GetPriceSensitivity(c.gender, c.ageGroup);
    double brandSens = RiskTable::GetBrandSensitivity(c.gender, c.ageGroup);

    // 연령대/성별에 맞는 PI 사용
    double scorePrice = dist(rng) * priceSens * co.priceIndex[gIdx][aIdx];
    double scoreBrand = dist(rng) * brandSens * co.adIndex;
    double scoreCommission = dist(rng) * co.commissionIndex;

    return GameConst::WEIGHT_PRICE * scorePrice
        + GameConst::WEIGHT_BRAND * scoreBrand
        + GameConst::WEIGHT_COMMISSION * scoreCommission;
}

// ── 계약자별 회사 선택 시뮬레이션 ─────────────────────────────
void GameLogic::SimulateConsumerChoice(std::vector<Consumer>& consumers,
    std::vector<CompanyData>& companies)
{
    CalcCompanyIndices(companies);

    for (auto& consumer : consumers) {
        double maxScore = -1.0;
        int    chosen = -1;

        for (const auto& co : companies) {
            double score = m_attrFunc(consumer, co, m_rng);
            if (score > maxScore) {
                maxScore = score;
                chosen = co.id;
            }
        }
        consumer.chosenCompany = chosen;
    }
}

// ── 사고 발생 판정 ────────────────────────────────────────────
void GameLogic::SimulateAccidents(std::vector<Consumer>& consumers)
{
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    for (auto& c : consumers) {
        double threshold = c.mortalityRate * m_accidentCoeff;
        c.accident = (dist(m_rng) <= threshold);
    }
}

// ── 손익 계산 (V1) ────────────────────────────────────────────
RoundResult GameLogic::CalcRoundResult(
    int companyId,
    const CompanyData& input,
    const std::vector<Consumer>& consumers,
    double currentCapital,
    double stockReturnRate,
    double bondRate,
    int roundNumber)
{
    RoundResult result{};
    result.companyId = companyId;
    result.roundNumber = roundNumber;


    // 위험보험료 총합 계산 (투자 기반)
    double totalNetPremium = 0.0;

    // 연령대/성별별 상세 집계
    for (const auto& c : consumers) {
        if (c.chosenCompany != companyId) continue;

        int gIdx = (c.gender == 'M') ? 0 : 1;
        int aIdx = RiskTable::AgeGroupToIndex(c.ageGroup);

        result.stats[gIdx][aIdx].policyholderCount++;
        result.stats[gIdx][aIdx].premiumIncome +=
            input.grossPremium[gIdx][aIdx];
        result.stats[gIdx][aIdx].claimsPaid +=
            c.accident ? GameConst::INSURANCE_PAYOUT : 0.0;

        result.stats[gIdx][aIdx].grossPremiumPerPerson = input.grossPremium[gIdx][aIdx];
        
        if (c.accident)
            result.stats[gIdx][aIdx].accidentCount++;

        totalNetPremium += input.netPremium[gIdx][aIdx];
    }

    // 위험률차 손익 계산 (성별별)
    for (int g = 0; g < 2; g++) {
        for (int a = 0; a < 6; a++) {
            result.stats[g][a].underwritingProfit =
                result.stats[g][a].premiumIncome
                - result.stats[g][a].claimsPaid;
        }
    }

    // P1 (남자 위험률차 손익 합계)
    result.underwritingProfitMale = 0.0;
    for (int a = 0; a < 6; a++)
        result.underwritingProfitMale += result.stats[0][a].underwritingProfit;

    // P2 (여자 위험률차 손익 합계)
    result.underwritingProfitFemale = 0.0;
    for (int a = 0; a < 6; a++)
        result.underwritingProfitFemale += result.stats[1][a].underwritingProfit;

    result.underwritingProfitTotal =
        result.underwritingProfitMale + result.underwritingProfitFemale;

    // 사업비차 손익 계산
    // A = 위험보험료 총합 × 사업비율
    result.expectedExpense = totalNetPremium * input.expenseRatio;
    // B = 수수료율 × A
    result.actualCommission = input.commissionRatio * result.expectedExpense;
    // C = 광고비율 × A
    result.actualAdvertising = input.advertisingRatio * result.expectedExpense;
    // P3 = A - B - C
    result.expenseProfit = result.expectedExpense
        - result.actualCommission
        - result.actualAdvertising;

    // 투자손익 계산 (V1)
    // 투자 가능 자금 = 자본금 + 위험보험료 총합 × (1 - 사업비율)
    double investable = currentCapital
        + totalNetPremium * (1.0 - input.expenseRatio);

    result.stockReturn = input.stockRatio * investable * stockReturnRate;
    result.bondReturn = (1.0 - input.stockRatio) * investable * (bondRate / 100.0);
    result.investmentReturn = result.stockReturn + result.bondReturn;

    // 총손익 = P1 + P2 + P3 + P4
    result.totalProfit = result.underwritingProfitTotal
        + result.expenseProfit
        + result.investmentReturn;

    // 누적 자본금
    result.capital = currentCapital + result.totalProfit;

    return result;
}

// ── 순위 결정 ─────────────────────────────────────────────────
void GameLogic::AssignRanks(std::vector<RoundResult>& results)
{
    std::sort(results.begin(), results.end(),
        [](const RoundResult& a, const RoundResult& b) {
            return a.capital > b.capital;
        });

    for (int i = 0; i < static_cast<int>(results.size()); i++)
        results[i].rank = i + 1;
}
