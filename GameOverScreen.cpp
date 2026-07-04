#include "GameOverScreen.h"
#include "imgui.h"
#include "implot.h"
#include <algorithm>

GameOverScreen::GameOverScreen(ClientState* state) : m_state(state) {}

void GameOverScreen::Render()
{
    ImGui::TextColored(ImVec4(1, 1, 0, 1), "[ 게임 종료 - 최종 순위 ]");
    ImGui::Separator();

    const auto& results = m_state->roundResults;
    if (!results.empty()) {
        auto sorted = results;
        std::sort(sorted.begin(), sorted.end(),
            [](const CompanyRoundData& a, const CompanyRoundData& b) {
                return a.capital > b.capital;
            });

        char buf[64];
        for (int i = 0; i < (int)sorted.size(); i++) {
            const auto& r = sorted[i];
            bool isMe = (r.companyId == m_state->myPlayerId);
            ImVec4 color = (i == 0) ? ImVec4(1, 1, 0, 1) :
                isMe ? ImVec4(0, 1, 1, 1) : ImVec4(1, 1, 1, 1);
            snprintf(buf, sizeof(buf), "%.2f억", r.capital / 1e8);
            ImGui::TextColored(color, "%d위  %s%s  최종 자본금: %s",
                i + 1, r.companyName, isMe ? " (나)" : "", buf);
        }
    }

    ImGui::Spacing();

    if (!m_state->myHistory.empty()) {
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.8f, 0.8f, 0, 1), "[ 내 라운드별 성과 ]");

        // V1: 손익 3분류로 표시
        ImGui::BeginTable("myhist", 6,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
        ImGui::TableSetupColumn("라운드");
        ImGui::TableSetupColumn("위험률차손익");
        ImGui::TableSetupColumn("사업비차손익");
        ImGui::TableSetupColumn("투자손익");
        ImGui::TableSetupColumn("총손익");
        ImGui::TableSetupColumn("자본금");
        ImGui::TableHeadersRow();

        char b[64];
        for (int i = 0; i < (int)m_state->myHistory.size(); i++) {
            const auto& h = m_state->myHistory[i];
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::Text("%d라운드", i + 1);

            ImGui::TableSetColumnIndex(1);
            ImVec4 c1 = h.underwritingProfitTotal >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(c1, "%.2f억", h.underwritingProfitTotal / 1e8);

            ImGui::TableSetColumnIndex(2);
            ImVec4 c2 = h.expenseProfit >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(c2, "%.2f억", h.expenseProfit / 1e8);

            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%.2f억", h.investmentReturn / 1e8);

            ImGui::TableSetColumnIndex(4);
            ImVec4 c3 = h.totalProfit >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(c3, "%.2f억", h.totalProfit / 1e8);

            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%.2f억", h.capital / 1e8);
        }
        ImGui::EndTable();

        // 자본금 추이 차트
        std::vector<float> xs, ys;
        xs.push_back(0);
        ys.push_back((float)(GameConst::INITIAL_CAPITAL / 1e8));
        for (int i = 0; i < (int)m_state->myHistory.size(); i++) {
            xs.push_back((float)(i + 1));
            ys.push_back((float)(m_state->myHistory[i].capital / 1e8));
        }

        if (ImPlot::BeginPlot("자본금 추이", ImVec2(-1, 200))) {
            ImPlot::SetupAxes("라운드", "자본금(억)");
            ImPlot::SetupAxisLimits(ImAxis_X1, 0, GameConst::MAX_ROUNDS, ImPlotCond_Always);
            ImPlot::SetupAxisTicks(ImAxis_X1, 0, GameConst::MAX_ROUNDS, GameConst::MAX_ROUNDS + 1);
            ImPlot::PlotLine(m_state->myCompanyName.c_str(),
                xs.data(), ys.data(), (int)xs.size());
            ImPlot::EndPlot();
        }
    }
}