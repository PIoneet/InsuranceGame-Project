#include "GameSession.h"
#include <cstdio>
#include <algorithm>
#include <cstring>

GameSession::GameSession(NetworkServer* server)
    : m_server(server)
    , m_phase(GamePhase::Lobby)
{
    m_state.currentRound = 0;
    m_state.gameStarted = false;
    m_state.gameOver = false;
    m_state.submittedCount = 0;
    m_market.LoadEmbeddedData();
    InitAccidentData();
}

// ── 사고자료 초기화 ────────────────────────────────────────────
void GameSession::InitAccidentData()
{
    AccidentData& d = m_state.accidentData;

    // 보유계약 수 [성별 0=남,1=여][연령대 0~5][연도 0=2020..4=2024]
    // 남자
    int pc_m[6][5] = {
        { 1003426, 929233,  838479,  802597,  816403  }, // 20대
        { 1540316, 1462397, 1387604, 1368968, 1433470 }, // 30대
        { 2216209, 2153795, 2088436, 2057821, 2115709 }, // 40대
        { 2052539, 2115316, 2169710, 2283494, 2524628 }, // 50대
        { 894908,  1003864, 1104564, 1234442, 1460366 }, // 60대
        { 150497,  174590,  210040,  248655,  318944  }, // 70+
    };
    // 여자
    int pc_f[6][5] = {
        { 870558,  811603,  732934,  711956,  741171  },
        { 1430444, 1351311, 1270760, 1260424, 1343053 },
        { 2166556, 2136978, 2100202, 2123136, 2258500 },
        { 1960871, 2007435, 2064110, 2281111, 2681665 },
        { 1066387, 1168631, 1254563, 1412059, 1728738 },
        { 311033,  346466,  396684,  452605,  556392  },
    };
    // 사고건수 남자
    int ac_m[6][5] = {
        { 295,  313,  301,  278,  166  },
        { 737,  663,  683,  668,  542  },
        { 1953, 1778, 1731, 1748, 1403 },
        { 4266, 4216, 3980, 4324, 3304 },
        { 4676, 5228, 5693, 5976, 4755 },
        { 2905, 3326, 4177, 4801, 4090 },
    };
    // 사고건수 여자
    int ac_f[6][5] = {
        { 172,  140,  149,  144,  108  },
        { 429,  421,  335,  332,  298  },
        { 1152, 1074, 968,  1131, 823  },
        { 1902, 1994, 1816, 2117, 1674 },
        { 2019, 2279, 2361, 2674, 1890 },
        { 3217, 3670, 4539, 5119, 4203 },
    };

    for (int a = 0; a < 6; a++) {
        for (int y = 0; y < 5; y++) {
            d.policyCount[0][a][y] = pc_m[a][y];
            d.policyCount[1][a][y] = pc_f[a][y];
            d.accidentCount[0][a][y] = ac_m[a][y];
            d.accidentCount[1][a][y] = ac_f[a][y];
            d.incidenceRate[0][a][y] = (pc_m[a][y] > 0)
                ? (double)ac_m[a][y] / pc_m[a][y] : 0.0;
            d.incidenceRate[1][a][y] = (pc_f[a][y] > 0)
                ? (double)ac_f[a][y] / pc_f[a][y] : 0.0;
        }
    }
}

// ── 플레이어 접속 ──────────────────────────────────────────────
void GameSession::OnPlayerJoin(int playerId, const char* companyName, const char* ceoName)
{
    if (m_state.gameStarted) return;

    PlayerState ps{};
    ps.playerId = playerId;
    ps.companyName = companyName;
    ps.ceoName = ceoName;
    ps.isReady = false;
    ps.hasSubmitted = false;
    ps.cumulativeCapital = GameConst::INITIAL_CAPITAL;
    m_state.players.push_back(ps);

    printf("[Session] 플레이어 참가: ID=%d 회사명=%s 대표=%s\n",
        playerId, companyName, ceoName);

    PKT_S2C_Welcome welcome{};
    InitPacket(welcome, PacketType::S2C_WELCOME);
    welcome.assignedId = playerId;
    welcome.maxPlayers = GameConst::MAX_PLAYERS;
    m_server->Send(playerId, &welcome, sizeof(welcome));

    SendPlayerList();
}

void GameSession::OnPlayerReady(int playerId)
{
    auto* p = FindPlayer(playerId);
    if (!p) return;
    p->isReady = true;
    SendPlayerList();
}

void GameSession::OnPlayerLeft(int playerId)
{
    auto it = std::remove_if(m_state.players.begin(), m_state.players.end(),
        [playerId](const PlayerState& p) { return p.playerId == playerId; });
    m_state.players.erase(it, m_state.players.end());
    SendPlayerList();
}

// ── 라운드 입력 제출 ───────────────────────────────────────────
void GameSession::OnInputSubmit(int playerId, const PKT_C2S_SubmitInput& pkt)
{
    if (m_phase != GamePhase::WaitingInput) return;

    auto* p = FindPlayer(playerId);
    if (!p || p->hasSubmitted) return;

    p->hasSubmitted = true;

    // PlayerInput 저장
    p->lastInput.playerId = playerId;
    p->lastInput.roundNumber = pkt.roundNumber;
    p->lastInput.expenseRatio = pkt.expenseRatio;
    p->lastInput.commissionRatio = pkt.commissionRatio;
    p->lastInput.advertisingRatio = pkt.advertisingRatio;
    p->lastInput.stockRatio = pkt.stockRatio;
    for (int g = 0; g < 2; g++)
        for (int a = 0; a < 6; a++) {
            p->lastInput.netPremium[g][a] = pkt.netPremium[g][a];
            p->lastInput.grossPremium[g][a] =
                pkt.netPremium[g][a] * (1.0 + pkt.expenseRatio);
        }

    m_pendingInputs[playerId] = pkt;
    m_state.submittedCount++;

    BroadcastWaitStatus();

    if (m_state.submittedCount >= (int)m_state.players.size())
        ProcessRound();
}

// ── 게임 시작 ──────────────────────────────────────────────────
void GameSession::StartGame()
{
    if (m_state.players.empty()) return;

    m_state.gameStarted = true;
    m_state.currentRound = 1;

    // 투자 날짜 랜덤 선정
    std::string baseDate = m_market.PickRandomBaseDate();
    std::string endDate = MarketData::GetOneYearLater(baseDate);

    m_state.investDate.baseDate = baseDate;
    m_state.investDate.endDate = endDate;

    const auto* basePt = m_market.FindByDate(baseDate);
    const auto* endPt = m_market.FindByDate(endDate);

    if (basePt) m_state.investDate.baseDateKospi = basePt->kospi;
    if (endPt)  m_state.investDate.endDateKospi = endPt->kospi;
    if (basePt) m_state.investDate.bondRate = basePt->bondRate;

    m_state.investDate.stockReturnRate =
        (m_state.investDate.baseDateKospi > 0)
        ? (m_state.investDate.endDateKospi / m_state.investDate.baseDateKospi)
        : 1.0;

    // 과거 5년치 데이터
    int baseYear = std::stoi(baseDate.substr(0, 4));
    std::string histStart = std::to_string(baseYear - GameConst::HISTORY_YEARS)
        + baseDate.substr(4);
    m_state.investDate.historyDates.clear();
    m_state.investDate.historyKospi.clear();
    m_state.investDate.historyBondRate.clear();
    auto history = m_market.GetRange(histStart, baseDate);
    for (const auto& h : history) {
        m_state.investDate.historyDates.push_back(h.date);
        m_state.investDate.historyKospi.push_back(h.kospi);
        m_state.investDate.historyBondRate.push_back(h.bondRate);
    }

    printf("[Session] 게임 시작! 기준날짜=%s\n", baseDate.c_str());

    SendGameStart();
}

// ── 라운드 계산 ────────────────────────────────────────────────
void GameSession::ProcessRound()
{
    m_phase = GamePhase::Processing;
    printf("[Session] 라운드 %d 계산 시작\n", m_state.currentRound);

    // 계약자 10만명 새로 생성
    m_lastConsumers = m_logic.GenerateConsumers();

    // CompanyData 구성
    std::vector<CompanyData> companies;
    for (const auto& p : m_state.players) {
        CompanyData cd{};
        cd.id = p.playerId;
        cd.expenseRatio = p.lastInput.expenseRatio;
        cd.commissionRatio = p.lastInput.commissionRatio;
        cd.advertisingRatio = p.lastInput.advertisingRatio;
        cd.stockRatio = p.lastInput.stockRatio;
        for (int g = 0; g < 2; g++)
            for (int a = 0; a < 6; a++) {
                cd.netPremium[g][a] = p.lastInput.netPremium[g][a];
                cd.grossPremium[g][a] = p.lastInput.grossPremium[g][a];
            }
        companies.push_back(cd);
    }

    // 계약자 회사 선택
    m_logic.SimulateConsumerChoice(m_lastConsumers, companies);

    // 사고 판정
    m_logic.SimulateAccidents(m_lastConsumers);

    // 손익 계산
    m_lastResults.clear();
    double stockReturn = m_state.investDate.stockReturnRate - 1.0;
    double bondRate = m_state.investDate.bondRate;

    for (const auto& p : m_state.players) {
        CompanyData* cd = nullptr;
        for (auto& c : companies)
            if (c.id == p.playerId) { cd = &c; break; }
        if (!cd) continue;

        RoundResult result = m_logic.CalcRoundResult(
            p.playerId, *cd, m_lastConsumers,
            p.cumulativeCapital,
            stockReturn, bondRate,
            m_state.currentRound);
        m_lastResults.push_back(result);
    }

    m_logic.AssignRanks(m_lastResults);

    // 자본금 업데이트
    for (const auto& r : m_lastResults) {
        auto* p = FindPlayer(r.companyId);
        if (p) {
            p->cumulativeCapital = r.capital;
            p->roundHistory.push_back(r);
            p->hasSubmitted = false;
        }
    }

    m_state.submittedCount = 0;
    m_pendingInputs.clear();

    printf("[Session] 라운드 %d 계산 완료\n", m_state.currentRound);

    BroadcastRoundResult();
    for (const auto& p : m_state.players)
        SendPrivateData(p.playerId);

    m_phase = GamePhase::ShowResult;
}

// ── 다음 라운드 ────────────────────────────────────────────────
void GameSession::AdvanceToNextRound()
{
    if (m_state.currentRound >= GameConst::MAX_ROUNDS) {
        m_state.gameOver = true;
        m_phase = GamePhase::GameOver;
        BroadcastGameOver();
        return;
    }

    m_state.currentRound++;
    m_phase = GamePhase::WaitingInput;

    for (const auto& p : m_state.players) {
        PKT_S2C_RoundBegin pkt{};
        InitPacket(pkt, PacketType::S2C_ROUND_BEGIN);
        pkt.roundNumber = m_state.currentRound;
        pkt.timeoutSeconds = GameConst::DECISION_TIMEOUT;
        pkt.currentCapital = p.cumulativeCapital;
        m_server->Send(p.playerId, &pkt, sizeof(pkt));
    }
}

// ── 브로드캐스트: 라운드 결과 ──────────────────────────────────
void GameSession::BroadcastRoundResult()
{
    PKT_S2C_RoundResult pkt{};
    InitPacket(pkt, PacketType::S2C_ROUND_RESULT);
    pkt.roundNumber = m_state.currentRound;
    pkt.companyCount = static_cast<int>(m_lastResults.size());
    pkt.stockReturnRate = m_state.investDate.stockReturnRate - 1.0;
    pkt.bondRate = m_state.investDate.bondRate;

    for (int i = 0; i < pkt.companyCount && i < GameConst::MAX_PLAYERS; i++) {
        const auto& r = m_lastResults[i];
        auto* p = FindPlayer(r.companyId);
        CompanyRoundData& cd = pkt.companies[i];

        cd.companyId = r.companyId;
        cd.roundNumber = r.roundNumber;
        if (p) strncpy_s(cd.companyName, p->companyName.c_str(), 31);

        // 연령대/성별별 상세
        for (int g = 0; g < 2; g++)
            for (int a = 0; a < 6; a++) {
                cd.stats[g][a].policyholderCount = r.stats[g][a].policyholderCount;
                cd.stats[g][a].premiumIncome = r.stats[g][a].premiumIncome;
                cd.stats[g][a].claimsPaid = r.stats[g][a].claimsPaid;
                cd.stats[g][a].underwritingProfit = r.stats[g][a].underwritingProfit;
                cd.stats[g][a].accidentCount = r.stats[g][a].accidentCount;
                cd.stats[g][a].grossPremiumPerPerson = r.stats[g][a].grossPremiumPerPerson; 
            }

        cd.underwritingProfitMale = r.underwritingProfitMale;
        cd.underwritingProfitFemale = r.underwritingProfitFemale;
        cd.underwritingProfitTotal = r.underwritingProfitTotal;
        cd.expectedExpense = r.expectedExpense;
        cd.actualCommission = r.actualCommission;
        cd.actualAdvertising = r.actualAdvertising;
        cd.expenseProfit = r.expenseProfit;
        cd.stockReturn = r.stockReturn;
        cd.bondReturn = r.bondReturn;
        cd.investmentReturn = r.investmentReturn;
        cd.totalProfit = r.totalProfit;
        cd.capital = r.capital;
        cd.rank = r.rank;
    }

    m_server->Broadcast(&pkt, sizeof(pkt));
}

// ── 개인 데이터 전송 ───────────────────────────────────────────
void GameSession::SendPrivateData(int playerId)
{
    PKT_S2C_PrivateData pkt{};
    InitPacket(pkt, PacketType::S2C_PRIVATE_DATA);
    pkt.playerId = playerId;

    for (const auto& r : m_lastResults) {
        if (r.companyId != playerId) continue;
        for (int g = 0; g < 2; g++)
            for (int a = 0; a < 6; a++) {
                pkt.stats[g][a].policyholderCount = r.stats[g][a].policyholderCount;
                pkt.stats[g][a].premiumIncome = r.stats[g][a].premiumIncome;
                pkt.stats[g][a].claimsPaid = r.stats[g][a].claimsPaid;
                pkt.stats[g][a].underwritingProfit = r.stats[g][a].underwritingProfit;
                pkt.stats[g][a].accidentCount = r.stats[g][a].accidentCount;
                pkt.stats[g][a].grossPremiumPerPerson = r.stats[g][a].grossPremiumPerPerson;
            }
        break;
    }
    m_server->Send(playerId, &pkt, sizeof(pkt));
}

void GameSession::SendPlayerList()
{
    PKT_S2C_PlayerList pkt{};
    InitPacket(pkt, PacketType::S2C_PLAYER_LIST);
    pkt.playerCount = static_cast<int>(m_state.players.size());
    for (int i = 0; i < pkt.playerCount && i < GameConst::MAX_PLAYERS; i++) {
        const auto& p = m_state.players[i];
        pkt.players[i].playerId = p.playerId;
        strncpy_s(pkt.players[i].companyName, p.companyName.c_str(), 31);
        strncpy_s(pkt.players[i].ceoName, p.ceoName.c_str(), 31);
        pkt.players[i].isReady = p.isReady;
        pkt.players[i].hasSubmitted = p.hasSubmitted;
    }
    m_server->Broadcast(&pkt, sizeof(pkt));
}

void GameSession::BroadcastWaitStatus()
{
    PKT_S2C_WaitSubmit pkt{};
    InitPacket(pkt, PacketType::S2C_WAIT_SUBMIT);
    pkt.submittedCount = m_state.submittedCount;
    pkt.totalCount = static_cast<int>(m_state.players.size());
    m_server->Broadcast(&pkt, sizeof(pkt));
}

void GameSession::SendGameStart()
{
    PKT_S2C_GameStart pkt{};
    InitPacket(pkt, PacketType::S2C_GAME_START);
    pkt.totalRounds = GameConst::MAX_ROUNDS;
    strncpy_s(pkt.baseDate, m_state.investDate.baseDate.c_str(), 15);
    strncpy_s(pkt.endDate, m_state.investDate.endDate.c_str(), 15);
    pkt.baseDateKospi = m_state.investDate.baseDateKospi;
    pkt.endDateKospi = m_state.investDate.endDateKospi;
    pkt.bondRate = m_state.investDate.bondRate;
    pkt.historyCount = static_cast<int>(m_state.investDate.historyDates.size());
    
    
    
    // 사고자료 채우기
    for (int g = 0; g < 2; g++)
        for (int a = 0; a < 6; a++)
            for (int y = 0; y < 5; y++) {
                pkt.policyCount[g][a][y] = m_state.accidentData.policyCount[g][a][y];
                pkt.accidentCount[g][a][y] = m_state.accidentData.accidentCount[g][a][y];
            }
    
    
    m_server->Broadcast(&pkt, sizeof(pkt));

    for (int i = 0; i < pkt.historyCount; i++) {
        PKT_S2C_HistoryData hdp{};
        InitPacket(hdp, PacketType::S2C_HISTORY_DATA);
        hdp.index = i;
        hdp.totalCount = pkt.historyCount;
        strncpy_s(hdp.date, m_state.investDate.historyDates[i].c_str(), 15);
        hdp.kospi = m_state.investDate.historyKospi[i];
        hdp.bondRate = m_state.investDate.historyBondRate[i];
        m_server->Broadcast(&hdp, sizeof(hdp));
    }

    m_phase = GamePhase::WaitingInput;
    for (const auto& p : m_state.players) {
        PKT_S2C_RoundBegin rb{};
        InitPacket(rb, PacketType::S2C_ROUND_BEGIN);
        rb.roundNumber = 1;
        rb.timeoutSeconds = GameConst::DECISION_TIMEOUT;
        rb.currentCapital = p.cumulativeCapital;
        m_server->Send(p.playerId, &rb, sizeof(rb));
    }
}

void GameSession::BroadcastGameOver()
{
    PKT_S2C_GameOver pkt{};
    InitPacket(pkt, PacketType::S2C_GAME_OVER);
    pkt.playerCount = static_cast<int>(m_state.players.size());

    std::vector<const PlayerState*> sorted;
    for (const auto& p : m_state.players) sorted.push_back(&p);
    std::sort(sorted.begin(), sorted.end(),
        [](const PlayerState* a, const PlayerState* b) {
            return a->cumulativeCapital > b->cumulativeCapital;
        });

    for (int i = 0; i < (int)sorted.size() && i < GameConst::MAX_PLAYERS; i++) {
        pkt.rankings[i].rank = i + 1;
        pkt.rankings[i].playerId = sorted[i]->playerId;
        pkt.rankings[i].finalCapital = sorted[i]->cumulativeCapital;
        strncpy_s(pkt.rankings[i].companyName,
            sorted[i]->companyName.c_str(), 31);
    }
    m_server->Broadcast(&pkt, sizeof(pkt));
    printf("[Session] 게임 종료!\n");
}

void GameSession::Update() {}

void GameSession::ForceNextPhase()
{
    if (m_phase == GamePhase::WaitingInput)
        ProcessRound();
}

PlayerState* GameSession::FindPlayer(int playerId)
{
    for (auto& p : m_state.players)
        if (p.playerId == playerId) return &p;
    return nullptr;
}