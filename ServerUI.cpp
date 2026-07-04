#include "ServerUI.h"
#include "imgui.h"
#include <cstdio>
#include <cmath>
#include <algorithm>

ServerUI::ServerUI(GameSession* session)
    : m_session(session)
{
}

char* ServerUI::FmtCapital(double val, char* buf, int bufSize)
{
    snprintf(buf, bufSize, "%.2f억", val / 1e8);
    return buf;
}

void ServerUI::Render()
{
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::Begin("서버 대시보드", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus);

    const GameState& gs = m_session->GetGameState();
    ImGui::TextColored(ImVec4(1, 1, 0, 1), "보험회사 경영 대전  |  서버 대시보드");
    ImGui::SameLine();
    ImGui::Text("  라운드: %d / %d   |   접속: %d명",
        gs.currentRound, GameConst::MAX_ROUNDS, (int)gs.players.size());

    // ── 사고계수 조정 (항상 표시, 클라 비공개) ──────────────
    ImGui::SameLine(0, 40);
    ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "사고계수:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(140);
    float coeff = static_cast<float>(m_session->GetAccidentCoeff());
    if (ImGui::InputFloat("##coeff", &coeff, 0.1f, 1.0f, "%.2f"))
        m_session->SetAccidentCoeff(static_cast<double>(coeff));

    ImGui::Separator();

    GamePhase phase = m_session->GetPhase();
    switch (phase) {
    case GamePhase::Lobby:        DrawLobbyPanel();      break;
    case GamePhase::WaitingInput: DrawRoundInputPanel(); break;
    case GamePhase::ShowResult:   DrawResultPanel();     break;
    case GamePhase::GameOver:     DrawGameOverPanel();   break;
    default: ImGui::Text("처리 중..."); break;
    }

    ImGui::End();
}

// ── 로비 ────────────────────────────────────────────────────────
void ServerUI::DrawLobbyPanel()
{
    const GameState& gs = m_session->GetGameState();
    ImGui::TextColored(ImVec4(0.5f, 1, 0.5f, 1), "[ 로비 - 플레이어 대기 중 ]");
    ImGui::Spacing();

    ImGui::BeginTable("players", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("ID");
    ImGui::TableSetupColumn("회사명");
    ImGui::TableSetupColumn("대표자명");
    ImGui::TableSetupColumn("준비");
    ImGui::TableHeadersRow();

    for (const auto& p : gs.players) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0); ImGui::Text("%d", p.playerId);
        ImGui::TableSetColumnIndex(1); ImGui::Text("%s", p.companyName.c_str());
        ImGui::TableSetColumnIndex(2); ImGui::Text("%s", p.ceoName.c_str());
        ImGui::TableSetColumnIndex(3);
        if (p.isReady) ImGui::TextColored(ImVec4(0, 1, 0, 1), "준비");
        else           ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "대기");
    }
    ImGui::EndTable();

    ImGui::Spacing();
    if (gs.players.size() >= 2) {
        if (ImGui::Button("게임 시작", ImVec2(200, 40)))
            m_session->StartGame();
    }
    else {
        ImGui::TextDisabled("플레이어가 2명 이상이어야 시작 가능합니다");
    }
}

// ── 라운드 입력 대기 ────────────────────────────────────────────
void ServerUI::DrawRoundInputPanel()
{
    const GameState& gs = m_session->GetGameState();
    ImGui::TextColored(ImVec4(1, 1, 0, 1),
        "[ 라운드 %d / %d - 입력 대기 ]", gs.currentRound, GameConst::MAX_ROUNDS);

    ImGui::Spacing();
    ImGui::Text("기준 날짜: %s   |   1년 뒤: %s",
        gs.investDate.baseDate.c_str(), gs.investDate.endDate.c_str());
    ImGui::Separator();

    // 플레이어 제출 현황
    ImGui::Text("플레이어 현황");
    ImGui::BeginTable("inputs", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("회사명");
    ImGui::TableSetupColumn("자본금");
    ImGui::TableSetupColumn("사업비율");
    ImGui::TableSetupColumn("수수료율");
    ImGui::TableSetupColumn("주식비중");
    ImGui::TableSetupColumn("제출");
    ImGui::TableHeadersRow();

    char buf[64];
    for (const auto& p : gs.players) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0); ImGui::Text("%s", p.companyName.c_str());
        ImGui::TableSetColumnIndex(1); ImGui::Text("%s", FmtCapital(p.cumulativeCapital, buf, sizeof(buf)));
        if (p.hasSubmitted) {
            ImGui::TableSetColumnIndex(2); ImGui::Text("%.1f%%", p.lastInput.expenseRatio * 100.0);
            ImGui::TableSetColumnIndex(3); ImGui::Text("%.1f%%", p.lastInput.commissionRatio * 100.0);
            ImGui::TableSetColumnIndex(4); ImGui::Text("%.1f%%", p.lastInput.stockRatio * 100.0);
            ImGui::TableSetColumnIndex(5); ImGui::TextColored(ImVec4(0, 1, 0, 1), "완료");
        }
        else {
            ImGui::TableSetColumnIndex(2); ImGui::TextDisabled("-");
            ImGui::TableSetColumnIndex(3); ImGui::TextDisabled("-");
            ImGui::TableSetColumnIndex(4); ImGui::TextDisabled("-");
            ImGui::TableSetColumnIndex(5); ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "대기");
        }
    }
    ImGui::EndTable();

    ImGui::Spacing();
    ImGui::Text("제출 현황: %d / %d", gs.submittedCount, (int)gs.players.size());
    if (ImGui::Button("강제 다음 단계", ImVec2(200, 35)))
        m_session->ForceNextPhase();
}

// ── 라운드 결과 ─────────────────────────────────────────────────
void ServerUI::DrawResultPanel()
{
    const GameState& gs = m_session->GetGameState();
    const auto& results = m_session->GetLastResults();

    ImGui::TextColored(ImVec4(0, 1, 1, 1), "[ 라운드 %d 결과 ]", gs.currentRound);
    ImGui::Text("주식 수익률: %.2f%%   |   채권 금리: %.2f%%",
        (gs.investDate.stockReturnRate - 1.0) * 100.0,
        gs.investDate.bondRate);
    ImGui::Separator();

    // 결과 요약 테이블
    float rowH = ImGui::GetTextLineHeightWithSpacing();
    float tblH = rowH * (results.size() + 1) + 8;
    ImGui::BeginTable("results", 8,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg,
        ImVec2(0, tblH));
    ImGui::TableSetupColumn("순위");
    ImGui::TableSetupColumn("회사명");
    ImGui::TableSetupColumn("위험률차손익");
    ImGui::TableSetupColumn("사업비차손익");
    ImGui::TableSetupColumn("투자손익");
    ImGui::TableSetupColumn("총손익");
    ImGui::TableSetupColumn("자본금");
    ImGui::TableSetupColumn("전라운드대비");
    ImGui::TableHeadersRow();

    char buf[64];
    for (const auto& r : results) {
        const PlayerState* p = nullptr;
        for (const auto& pl : gs.players)
            if (pl.playerId == r.companyId) { p = &pl; break; }

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0); ImGui::Text("%d위", r.rank);
        ImGui::TableSetColumnIndex(1); ImGui::Text("%s", p ? p->companyName.c_str() : "?");

        ImGui::TableSetColumnIndex(2);
        ImVec4 c1 = r.underwritingProfitTotal >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
        ImGui::TextColored(c1, "%s", FmtCapital(r.underwritingProfitTotal, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(3);
        ImVec4 c2 = r.expenseProfit >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
        ImGui::TextColored(c2, "%s", FmtCapital(r.expenseProfit, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(4);
        ImGui::Text("%s", FmtCapital(r.investmentReturn, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(5);
        ImVec4 c3 = r.totalProfit >= 0 ? ImVec4(0, 1, 0.5f, 1) : ImVec4(1, 0.3f, 0.3f, 1);
        ImGui::TextColored(c3, "%s", FmtCapital(r.totalProfit, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(6);
        ImGui::Text("%s", FmtCapital(r.capital, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(7);
        double prev = GameConst::INITIAL_CAPITAL;
        if (p && p->roundHistory.size() >= 2)
            prev = p->roundHistory[p->roundHistory.size() - 2].capital;
        double diff = r.capital - prev;
        ImVec4 dc = diff >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
        ImGui::TextColored(dc, "%s%s", diff >= 0 ? "+" : "",
            FmtCapital(diff, buf, sizeof(buf)));
    }
    ImGui::EndTable();

    ImGui::Spacing();
    DrawConsumerPanel();
    DrawAttractivenessPanel();

    ImGui::Spacing();
    if (gs.currentRound < GameConst::MAX_ROUNDS) {
        if (ImGui::Button("다음 라운드", ImVec2(200, 40)))
            m_session->AdvanceToNextRound();
    }
    else {
        if (ImGui::Button("게임 종료 및 최종 순위 발표", ImVec2(280, 40)))
            m_session->AdvanceToNextRound();
    }
}

// ── 계약자 분포 ─────────────────────────────────────────────────
void ServerUI::DrawConsumerPanel()
{
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0, 1), "[ 전체 계약자 분포 (이번 라운드) ]");
    ImGui::Separator();

    const GameState& gs = m_session->GetGameState();
    const auto& consumers = m_session->GetLastConsumers();
    const auto& players = gs.players;

    if (consumers.empty()) {
        ImGui::TextDisabled("아직 라운드 결과가 없습니다.");
        return;
    }

    int ages[6] = { 20,30,40,50,60,70 };
    ImGui::BeginTable("consumers", (int)players.size() + 1,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("연령대/성별");
    for (const auto& p : players)
        ImGui::TableSetupColumn(p.companyName.c_str());
    ImGui::TableHeadersRow();

    for (int a = 0; a < 6; a++) {
        for (int g = 0; g < 2; g++) {
            char gender = (g == 0) ? 'M' : 'F';
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%d대 %s", ages[a], g == 0 ? "남" : "여");
            for (int pi = 0; pi < (int)players.size(); pi++) {
                int cnt = 0;
                for (const auto& c : consumers)
                    if (c.ageGroup == ages[a] && c.gender == gender
                        && c.chosenCompany == players[pi].playerId)
                        cnt++;
                ImGui::TableSetColumnIndex(pi + 1);
                ImGui::Text("%d", cnt);
            }
        }
    }
    ImGui::EndTable();
}

// ── 매력도/지수 패널 ────────────────────────────────────────────
void ServerUI::DrawAttractivenessPanel()
{
    const GameState& gs = m_session->GetGameState();
    const auto& consumers = m_session->GetLastConsumers();
    const auto& players = gs.players;

    if (consumers.empty() || players.empty()) return;

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0, 1),
        "[ 회사별 지수 및 연령대/성별 선택 비율 ]");
    ImGui::Separator();

    // 평균 수수료율/광고비율
    double avgComm = 0, avgAd = 0;
    for (const auto& p : players) {
        avgComm += p.lastInput.commissionRatio;
        avgAd += p.lastInput.advertisingRatio;
    }
    avgComm /= players.size();
    avgAd /= players.size();

    // 연령대/성별별 평균 영업보험료
    double avgGross[2][6] = {};
    for (int g = 0; g < 2; g++)
        for (int a = 0; a < 6; a++) {
            double sum = 0;
            for (const auto& p : players)
                sum += p.lastInput.grossPremium[g][a];
            avgGross[g][a] = sum / players.size();
        }

    // XI, AI 지수 테이블
    ImGui::BeginTable("indices", (int)players.size() + 1,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("지수");
    for (const auto& p : players)
        ImGui::TableSetupColumn(p.companyName.c_str());
    ImGui::TableHeadersRow();

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0); ImGui::Text("수수료지수(XI)");
    for (int pi = 0; pi < (int)players.size(); pi++) {
        double XI = (avgComm > 0) ? players[pi].lastInput.commissionRatio / avgComm : 0;
        ImGui::TableSetColumnIndex(pi + 1); ImGui::Text("%.3f", XI);
    }

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0); ImGui::Text("광고비지수(AI)");
    for (int pi = 0; pi < (int)players.size(); pi++) {
        double AI = (avgAd > 0) ? players[pi].lastInput.advertisingRatio / avgAd : 0;
        ImGui::TableSetColumnIndex(pi + 1); ImGui::Text("%.3f", AI);
    }
    ImGui::EndTable();

    // 연령대/성별별 PI + 선택 비율
    ImGui::Spacing();
    ImGui::Text("[ 연령대/성별별 가격지수(PI) 및 선택 비율 ]");

    int ages[6] = { 20,30,40,50,60,70 };
    int colCnt = 1 + (int)players.size() * 2; // PI + 선택비율
    ImGui::BeginTable("selectRatio", colCnt,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("연령대/성별");
    for (const auto& p : players) {
        char h1[48], h2[48];
        snprintf(h1, sizeof(h1), "%s PI", p.companyName.c_str());
        snprintf(h2, sizeof(h2), "%s 선택%%", p.companyName.c_str());
        ImGui::TableSetupColumn(h1);
        ImGui::TableSetupColumn(h2);
    }
    ImGui::TableHeadersRow();

    for (int a = 0; a < 6; a++) {
        for (int g = 0; g < 2; g++) {
            char gender = (g == 0) ? 'M' : 'F';
            int total = 0;
            for (const auto& c : consumers)
                if (c.ageGroup == ages[a] && c.gender == gender)
                    total++;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%d대 %s", ages[a], g == 0 ? "남" : "여");

            for (int pi = 0; pi < (int)players.size(); pi++) {
                // PI
                double PI = (players[pi].lastInput.grossPremium[g][a] > 0)
                    ? avgGross[g][a] / players[pi].lastInput.grossPremium[g][a] : 0;
                ImGui::TableSetColumnIndex(pi * 2 + 1);
                ImGui::Text("%.3f", PI);

                // 선택 비율
                int cnt = 0;
                for (const auto& c : consumers)
                    if (c.ageGroup == ages[a] && c.gender == gender
                        && c.chosenCompany == players[pi].playerId)
                        cnt++;
                ImGui::TableSetColumnIndex(pi * 2 + 2);
                if (total > 0) {
                    float ratio = (float)cnt / total * 100.0f;
                    ImVec4 col = ratio >= 50.0f ? ImVec4(0, 1, 0.5f, 1) : ImVec4(1, 1, 1, 1);
                    ImGui::TextColored(col, "%.0f%%", ratio);
                }
                else {
                    ImGui::Text("-");
                }
            }
        }
    }
    ImGui::EndTable();
}

// ── 게임 종료 ───────────────────────────────────────────────────
void ServerUI::DrawGameOverPanel()
{
    const GameState& gs = m_session->GetGameState();
    ImGui::TextColored(ImVec4(1, 1, 0, 1), "[ 최종 순위 ]");
    ImGui::Spacing();

    std::vector<const PlayerState*> sorted;
    for (const auto& p : gs.players) sorted.push_back(&p);
    std::sort(sorted.begin(), sorted.end(),
        [](const PlayerState* a, const PlayerState* b) {
            return a->cumulativeCapital > b->cumulativeCapital;
        });

    char buf[64];
    for (int i = 0; i < (int)sorted.size(); i++) {
        ImVec4 color = (i == 0) ? ImVec4(1, 1, 0, 1) : ImVec4(1, 1, 1, 1);
        ImGui::TextColored(color, "%d위  %s (대표: %s)  최종 자본금: %s",
            i + 1,
            sorted[i]->companyName.c_str(),
            sorted[i]->ceoName.c_str(),
            FmtCapital(sorted[i]->cumulativeCapital, buf, sizeof(buf)));
    }
}