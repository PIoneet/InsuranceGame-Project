#pragma once
#include "GameTypes.h"
#include <string>
#include <vector>
#include <map>

// ============================================================
//  위험률 테이블 및 투자 데이터
//  엑셀(계약자.xlsx, 주식_금리.xlsx)에서 추출한 실제 데이터
// ============================================================

class RiskTable
{
public:
    // ── 사망 위험률 (9회 경험생명표) ────────────────────────
    // [성별: 0=남, 1=여][연령대 인덱스: 0=20대..5=70대]
    // 값: 소수 (예: 0.00027 = 0.027%)
    static constexpr double MORTALITY[2][6] = {
        // 남자:  20대       30대       40대       50대       60대       70대
              { 0.00027,  0.00046,  0.00073,  0.00176,  0.00441,  0.01123 },
        // 여자:  20대       30대       40대       50대       60대       70대
              { 0.00015,  0.00026,  0.00044,  0.00086,  0.00165,  0.00464 }
    };

    // 흡연 할증: ×1.1, 고혈압 할증: ×1.1
    static constexpr double SMOKER_SURCHARGE      = 1.1;
    static constexpr double HYPERTENSION_SURCHARGE = 1.1;

    // ── 소비자 민감도 (성별/연령대별) ───────────────────────
    // 가격 민감도: [성별][연령대]
    static constexpr double PRICE_SENSITIVITY[2][6] = {
        // 남:  20대  30대  40대  50대  60대  70대
              { 0.13, 0.14, 0.12, 0.12, 0.14, 0.13 },
        // 여:  20대  30대  40대  50대  60대  70대
              { 0.14, 0.14, 0.13, 0.13, 0.14, 0.14 }
    };

    // 브랜드 민감도: [성별][연령대]
    static constexpr double BRAND_SENSITIVITY[2][6] = {
        // 남:  20대  30대  40대  50대  60대  70대
              { 0.25, 0.21, 0.22, 0.21, 0.22, 0.22 },
        // 여:  20대  30대  40대  50대  60대  70대
              { 0.25, 0.22, 0.23, 0.22, 0.23, 0.23 }
    };

    // ── 연령대 인덱스 변환 ───────────────────────────────────
    static int AgeGroupToIndex(int ageGroup)
    {
        switch (ageGroup) {
            case 20: return 0;
            case 30: return 1;
            case 40: return 2;
            case 50: return 3;
            case 60: return 4;
            case 70: return 5;
            default: return 0;
        }
    }

    // ── 위험률 계산 ──────────────────────────────────────────
    static double GetMortalityRate(char gender, int ageGroup,
                                   bool smoker, bool hypertension)
    {
        int gIdx = (gender == 'M') ? 0 : 1;
        int aIdx = AgeGroupToIndex(ageGroup);
        double rate = MORTALITY[gIdx][aIdx];
        if (smoker)       rate *= SMOKER_SURCHARGE;
        if (hypertension) rate *= HYPERTENSION_SURCHARGE;
        return rate;
    }

    // ── 민감도 계산 ──────────────────────────────────────────
    static double GetPriceSensitivity(char gender, int ageGroup)
    {
        int gIdx = (gender == 'M') ? 0 : 1;
        int aIdx = AgeGroupToIndex(ageGroup);
        return PRICE_SENSITIVITY[gIdx][aIdx];
    }

    static double GetBrandSensitivity(char gender, int ageGroup)
    {
        int gIdx = (gender == 'M') ? 0 : 1;
        int aIdx = AgeGroupToIndex(ageGroup);
        return BRAND_SENSITIVITY[gIdx][aIdx];
    }
};

// ============================================================
//  주가 / 국고채 데이터 로더
// ============================================================

struct StockDataPoint
{
    std::string date;   // "2013-05-18"
    double      kospi;
    double      bondRate; // 국고채 5년 금리 (연%)
};

class MarketData
{
public:
    std::vector<StockDataPoint> data;

    // CSV 또는 하드코딩 데이터 로드
    void LoadEmbeddedData();

    // 특정 날짜의 데이터 조회
    const StockDataPoint* FindByDate(const std::string& date) const;

    // 날짜 범위 조회 (startDate~endDate)
    std::vector<StockDataPoint> GetRange(const std::string& startDate,
                                         const std::string& endDate) const;

    // 2006.01.01 ~ 2019.12.31 사이 랜덤 날짜 선정
    std::string PickRandomBaseDate() const;

    // baseDate로부터 1년 뒤 날짜 문자열 반환
    static std::string GetOneYearLater(const std::string& baseDate);
};
