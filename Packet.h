#pragma once
#include <cstdint>
#include <cstring>
#include "GameConstants.h"

// ============================================================
//  네트워크 패킷 정의 (V1)
// ============================================================

enum class PacketType : uint16_t
{
    // 클라 → 서버
    C2S_JOIN = 1,
    C2S_READY = 2,
    C2S_SUBMIT_INPUT = 3,

    // 서버 → 클라
    S2C_WELCOME = 101,
    S2C_PLAYER_LIST = 102,
    S2C_GAME_START = 103,
    S2C_ROUND_BEGIN = 104,
    S2C_ROUND_RESULT = 105,
    S2C_PRIVATE_DATA = 106,
    S2C_GAME_OVER = 107,
    S2C_PLAYER_JOINED = 108,
    S2C_PLAYER_LEFT = 109,
    S2C_WAIT_SUBMIT = 110,
    S2C_HISTORY_DATA = 111,
    S2C_ERROR = 199,
};

#pragma pack(push, 1)

struct PacketHeader
{
    uint16_t   size;
    PacketType type;
};

// ── C2S: 접속 ──────────────────────────────────────────────
struct PKT_C2S_Join
{
    PacketHeader header;
    char         companyName[32];
    char         ceoName[32];       // V1: 대표자명 추가
};

// ── C2S: 준비 완료 ─────────────────────────────────────────
struct PKT_C2S_Ready
{
    PacketHeader header;
};

// ── C2S: 라운드 입력값 제출 (V1) ───────────────────────────
struct PKT_C2S_SubmitInput
{
    PacketHeader header;
    int          roundNumber;

    // 성별/연령대별 위험보험료 [성별 0=남,1=여][연령대 0~5]
    double       netPremium[2][6];

    // 사업비 구조
    double       expenseRatio;      // 사업비율 (0.0~1.0)
    double       commissionRatio;   // 수수료율 (사업비 대비, 0.0~1.0)
    double       advertisingRatio;  // 광고비율 (사업비 대비, 0.0~1.0)

    // 투자
    double       stockRatio;        // 주식 투자 비중 (0.0~1.0)
};

// ── S2C: 접속 승인 ─────────────────────────────────────────
struct PKT_S2C_Welcome
{
    PacketHeader header;
    int          assignedId;
    int          maxPlayers;
};

// ── S2C: 플레이어 목록 ─────────────────────────────────────
struct PlayerInfo
{
    int  playerId;
    char companyName[32];
    char ceoName[32];       // V1: 대표자명 추가
    bool isReady;
    bool hasSubmitted;
};

struct PKT_S2C_PlayerList
{
    PacketHeader header;
    int          playerCount;
    PlayerInfo   players[GameConst::MAX_PLAYERS];
};

// ── S2C: 게임 시작 ─────────────────────────────────────────
struct PKT_S2C_GameStart
{
    PacketHeader header;
    int          totalRounds;
    char         baseDate[16];
    char         endDate[16];
    double       baseDateKospi;
    double       endDateKospi;
    double       bondRate;
    int          historyCount;

    // V1: 사고자료 포함
    // [성별 0=남,1=여][연령대 0~5][연도 0=2020..4=2024]
    int    policyCount[2][6][5];
    int    accidentCount[2][6][5];
};

// ── S2C: 과거 주가/금리 데이터 ─────────────────────────────
struct PKT_S2C_HistoryData
{
    PacketHeader header;
    int          index;
    int          totalCount;
    char         date[16];
    double       kospi;
    double       bondRate;
};

// ── S2C: 라운드 시작 ───────────────────────────────────────
struct PKT_S2C_RoundBegin
{
    PacketHeader header;
    int          roundNumber;
    int          timeoutSeconds;
    double       currentCapital;
};

// ── S2C: 회사별 라운드 결과 (V1) ───────────────────────────
struct AgeGenderStatPkt
{
    int    policyholderCount;
    double premiumIncome;
    double claimsPaid;
    double underwritingProfit;
    int    accidentCount;
    double grossPremiumPerPerson;  // V1 추가: 1인당 영업보험료
};

struct CompanyRoundData
{
    int    companyId;
    int    roundNumber;
    char   companyName[32];

    // 연령대/성별별 상세 [성별 0=남,1=여][연령대 0~5]
    AgeGenderStatPkt stats[2][6];

    // 위험률차 손익
    double underwritingProfitMale;
    double underwritingProfitFemale;
    double underwritingProfitTotal;

    // 사업비차 손익
    double expectedExpense;
    double actualCommission;
    double actualAdvertising;
    double expenseProfit;

    // 투자손익
    double stockReturn;
    double bondReturn;
    double investmentReturn;

    // 최종
    double totalProfit;
    double capital;
    int    rank;
};

struct PKT_S2C_RoundResult
{
    PacketHeader     header;
    int              roundNumber;
    int              companyCount;
    double           stockReturnRate;
    double           bondRate;
    CompanyRoundData companies[GameConst::MAX_PLAYERS];
};

// ── S2C: 개인 전용 데이터 (V1) ─────────────────────────────
// 본인 회사의 연령대/성별별 상세 현황
struct PKT_S2C_PrivateData
{
    PacketHeader     header;
    int              playerId;
    AgeGenderStatPkt stats[2][6];   // [성별][연령대]
};

// ── S2C: 대기 상태 알림 ────────────────────────────────────
struct PKT_S2C_WaitSubmit
{
    PacketHeader header;
    int          submittedCount;
    int          totalCount;
};

// ── S2C: 게임 종료 ─────────────────────────────────────────
struct FinalRankData
{
    int    rank;
    int    playerId;
    char   companyName[32];
    double finalCapital;
};

struct PKT_S2C_GameOver
{
    PacketHeader  header;
    int           playerCount;
    FinalRankData rankings[GameConst::MAX_PLAYERS];
};

// ── S2C: 오류 ──────────────────────────────────────────────
struct PKT_S2C_Error
{
    PacketHeader header;
    char         message[128];
};

#pragma pack(pop)

template<typename T>
inline void InitPacket(T& pkt, PacketType type)
{
    memset(&pkt, 0, sizeof(T));
    pkt.header.size = static_cast<uint16_t>(sizeof(T));
    pkt.header.type = type;
}
