#pragma once

// ============================================================
//  게임 상수 정의
//  값을 바꾸고 싶으면 여기서만 수정하면 됩니다
// ============================================================

namespace GameConst
{
    // ── 게임 진행 ──────────────────────────────────────────
    constexpr int   MAX_PLAYERS = 6;
    constexpr int   MAX_ROUNDS = 5;
    constexpr int   CONSUMER_COUNT = 100000;  // 10만명 (2000 × 50)
    constexpr int   DECISION_TIMEOUT = 300;

    // ── 자본 ───────────────────────────────────────────────
    constexpr double INITIAL_CAPITAL = 10'000'000'000.0;  // 초기 자본금 (100억)
    constexpr double INSURANCE_PAYOUT = 10'000'000.0;      // 사고 시 지급 보험금 (1천만)

    // ── 사고 판정 ──────────────────────────────────────────
    // 사고계수는 서버 UI에서 런타임으로 조정 가능 (클라이언트 비공개)
    // GameSession의 멤버 변수로 관리됨
    constexpr double DEFAULT_ACCIDENT_COEFF = 1.0;  // 기본값 1

    // ── 투자 날짜 범위 ─────────────────────────────────────
    constexpr int   INVEST_START_YEAR = 2006;
    constexpr int   INVEST_END_YEAR = 2019;
    constexpr int   HISTORY_YEARS = 5;

    // ── 네트워크 ───────────────────────────────────────────
    constexpr int   SERVER_PORT = 9000;
    constexpr int   RECV_BUFFER_SIZE = 65536;

    // ── 공식 가중치 (매력도 계산) ──────────────────────────
    constexpr double WEIGHT_PRICE = 1.0 / 3.0;
    constexpr double WEIGHT_BRAND = 1.0 / 3.0;
    constexpr double WEIGHT_COMMISSION = 1.0 / 3.0;

    // ── 연령대 인덱스 ──────────────────────────────────────
    // 0=20대, 1=30대, 2=40대, 3=50대, 4=60대, 5=70대
    constexpr int   AGE_GROUP_COUNT = 6;
    constexpr int   AGE_GROUPS[6] = { 20, 30, 40, 50, 60, 70 };
}

