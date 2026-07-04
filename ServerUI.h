#pragma once
#include "GameSession.h"

// ============================================================
//  서버 대시보드 UI (ImGui 기반)
//  서버 운영자가 보는 화면
//  - 플레이어 목록 및 입력 현황
//  - 게임 시작/다음 라운드 버튼
//  - 전체 손익 요약 테이블
//  - 계약자 분포 및 매력도 현황
// ============================================================

class ServerUI
{
public:
    ServerUI(GameSession* session);

    // 메인 루프에서 매 프레임 호출
    void Render();

private:
    GameSession* m_session;

    void DrawLobbyPanel();
    void DrawRoundInputPanel();
    void DrawResultPanel();
    void DrawGameOverPanel();
    void DrawConsumerPanel();
    void DrawAttractivenessPanel();

    // 숫자 포맷 헬퍼 (억원 단위)
    static char* FmtCapital(double val, char* buf, int bufSize);
};
