#pragma once
#include "../InsuranceLib/GameTypes.h"
#include "../InsuranceLib/GameLogic.h"
#include "../InsuranceLib/Packet.h"
#include "NetworkServer.h"
#include <vector>
#include <map>

// ============================================================
//  게임 세션 관리 (V1)
// ============================================================

enum class GamePhase
{
    Lobby,
    WaitingInput,
    Processing,
    ShowResult,
    GameOver
};

class GameSession
{
public:
    GameSession(NetworkServer* server);

    // ── 플레이어 관리 ──────────────────────────────────────
    void OnPlayerJoin(int playerId, const char* companyName, const char* ceoName);
    void OnPlayerReady(int playerId);
    void OnPlayerLeft(int playerId);
    void OnInputSubmit(int playerId, const PKT_C2S_SubmitInput& pkt);

    // ── 서버 UI에서 호출 ───────────────────────────────────
    void StartGame();
    void AdvanceToNextRound();
    void ForceNextPhase();

    // ── 사고계수 런타임 조정 (서버 UI 전용, 클라 비공개) ───
    void   SetAccidentCoeff(double coeff) { m_logic.SetAccidentCoeff(coeff); }
    double GetAccidentCoeff()       const { return m_logic.GetAccidentCoeff(); }

    // ── 상태 조회 (서버 UI용) ──────────────────────────────
    const GameState& GetGameState()    const { return m_state; }
    GamePhase                       GetPhase()        const { return m_phase; }
    const std::vector<RoundResult>& GetLastResults()  const { return m_lastResults; }
    const std::vector<Consumer>& GetLastConsumers() const { return m_lastConsumers; }

    void Update();

private:
    NetworkServer* m_server;
    GameState                   m_state;
    GamePhase                   m_phase;
    GameLogic                   m_logic;
    MarketData                  m_market;

    std::map<int, PKT_C2S_SubmitInput> m_pendingInputs;
    std::vector<RoundResult>    m_lastResults;
    std::vector<Consumer>       m_lastConsumers;

    void ProcessRound();
    void BroadcastRoundResult();
    void SendPrivateData(int playerId);
    void SendPlayerList();
    void BroadcastWaitStatus();
    void SendGameStart();
    void BroadcastGameOver();
    void InitAccidentData();    // 사고자료 초기화

    PlayerState* FindPlayer(int playerId);
};
