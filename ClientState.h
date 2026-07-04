#pragma once
#include "../InsuranceLib/GameTypes.h"
#include "../InsuranceLib/Packet.h"
#include "TextureLoader.h"
#include <vector>
#include <string>

// ============================================================
//  클라이언트 공유 상태 (V1)
// ============================================================

enum class ClientScreen
{
    Lobby,
    IntroOffice,    // 사장실 이미지 화면
    IntroBuilding,  // 빌딩 이미지 화면
    PublicData,     // 주가/금리/사고자료 공개 데이터
    Input,          // 라운드 입력
    WaitResult,     // 결과 대기
    Result,         // 라운드 결과
    GameOver        // 최종 순위
};

struct ClientState
{
    // 내 정보
    int         myPlayerId = -1;
    std::string myCompanyName;
    std::string myCeoName;          // V1: 대표자명
    bool        connected = false;
    bool        gameStarted = false;

    ClientScreen currentScreen = ClientScreen::Lobby;

    // 현재 라운드 정보
    int     currentRound = 0;
    int     totalRounds = GameConst::MAX_ROUNDS;
    double  myCapital = GameConst::INITIAL_CAPITAL;
    bool    submitted = false;

    // 대기 현황
    int     submittedCount = 0;
    int     totalPlayerCount = 0;

    LoadedTexture* texOffice = nullptr;
    LoadedTexture* texBuilding = nullptr;

    // 투자 날짜 정보
    InvestmentDate investDate;

    // 사고자료 (서버에서 받은 공개 데이터)
    AccidentData accidentData;

    // 플레이어 목록
    std::vector<PlayerInfo> playerList;

    // 이번 라운드 결과 (전체 공개)
    std::vector<CompanyRoundData> roundResults;

    // 개인 전용 데이터 [성별 0=남,1=여][연령대 0~5]
    AgeGenderStatPkt privateData[2][6] = {};

    // 누적 결과 기록 (본인)
    std::vector<CompanyRoundData> myHistory;

    // 서버 연결 오류 메시지
    std::string errorMsg;

    // 라운드별 전체 결과 히스토리
    std::vector<std::vector<CompanyRoundData>> allRoundHistory;
};