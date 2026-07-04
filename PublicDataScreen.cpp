#include "PublicDataScreen.h"
#include "imgui.h"
#include "implot.h"
#include <cstring>
#include <vector>


static std::string FmtComma(int val)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "%d", val);
    std::string s(buf);
    int pos = (int)s.length() - 3;
    while (pos > 0) { s.insert(pos, ","); pos -= 3; }
    return s;
}


PublicDataScreen::PublicDataScreen(ClientState* state)
    : m_state(state)
{
}

void PublicDataScreen::Render()
{
    ImGui::TextColored(ImVec4(1, 1, 0, 1), "[ 게임 공개 데이터 ]");
    ImGui::Text("이 데이터를 참고하여 위험보험료 및 투자 비중을 결정하세요.");
    ImGui::Separator();

    if (ImGui::BeginTabBar("PublicDataTabs")) {
        if (ImGui::BeginTabItem("사고 자료")) {
            DrawAccidentData();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("주가 / 금리")) {
            DrawKospiChart();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("보험금 정보")) {
            DrawInsuranceInfo();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void PublicDataScreen::DrawAccidentData()
{
    const AccidentData& d = m_state->accidentData;
    const char* agelbl[6] = { "20대","30대","40대","50대","60대","70대" };
    const char* years[5] = { "2020","2021","2022","2023","2024" };

    ImGui::TextColored(ImVec4(1, 1, 0, 1), "[ 보유계약 수 및 사고건수 (2020~2024) ]");
    ImGui::TextDisabled("지난 5년동안 성별/연령별 주민 수와 사망자 수 입니다.");
    ImGui::TextDisabled("이 자료를 바탕으로 조발생률을 계산하고 안전할등을 더하여 위험률을 산출해주세요.");
    ImGui::TextDisabled("그 다음, 위험률에 가입금액 천만원을 곱하여 성별/연령별 위험보험료를 산출하여 입력하십시요.");

    ImGui::Spacing();

    if (ImGui::BeginTabBar("AccidentTabs")) {

        // ── 보유계약 수 ──────────────────────────────────────
        if (ImGui::BeginTabItem("보유계약 수")) {
            ImGui::Text("남자");
            ImGui::BeginTable("pc_m", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
            ImGui::TableSetupColumn("연령대");
            for (int y = 0; y < 5; y++) ImGui::TableSetupColumn(years[y]);
            ImGui::TableHeadersRow();
            for (int a = 0; a < 6; a++) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("%s", agelbl[a]);
                for (int y = 0; y < 5; y++) {
                    ImGui::TableSetColumnIndex(y + 1);
                    ImGui::Text("%s", FmtComma(d.policyCount[0][a][y]).c_str());
                }
            }
            ImGui::EndTable();

            ImGui::Spacing();
            ImGui::Text("여자");
            ImGui::BeginTable("pc_f", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
            ImGui::TableSetupColumn("연령대");
            for (int y = 0; y < 5; y++) ImGui::TableSetupColumn(years[y]);
            ImGui::TableHeadersRow();
            for (int a = 0; a < 6; a++) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("%s", agelbl[a]);
                for (int y = 0; y < 5; y++) {
                    ImGui::TableSetColumnIndex(y + 1);
                    ImGui::Text("%s", FmtComma(d.policyCount[1][a][y]).c_str());
                }
            }
            ImGui::EndTable();
            ImGui::EndTabItem();
        }

        // ── 사고건수 ─────────────────────────────────────────
        if (ImGui::BeginTabItem("사고건수")) {
            ImGui::Text("남자");
            ImGui::BeginTable("ac_m", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
            ImGui::TableSetupColumn("연령대");
            for (int y = 0; y < 5; y++) ImGui::TableSetupColumn(years[y]);
            ImGui::TableHeadersRow();
            for (int a = 0; a < 6; a++) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("%s", agelbl[a]);
                for (int y = 0; y < 5; y++) {
                    ImGui::TableSetColumnIndex(y + 1);
                    ImGui::Text("%s", FmtComma(d.accidentCount[0][a][y]).c_str());
                }
            }
            ImGui::EndTable();

            ImGui::Spacing();
            ImGui::Text("여자");
            ImGui::BeginTable("ac_f", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
            ImGui::TableSetupColumn("연령대");
            for (int y = 0; y < 5; y++) ImGui::TableSetupColumn(years[y]);
            ImGui::TableHeadersRow();
            for (int a = 0; a < 6; a++) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("%s", agelbl[a]);
                for (int y = 0; y < 5; y++) {
                    ImGui::TableSetColumnIndex(y + 1);
                    ImGui::Text("%s", FmtComma(d.accidentCount[1][a][y]).c_str());
                }
            }
            ImGui::EndTable();
            ImGui::EndTabItem();
        }
       
        ImGui::EndTabBar();
    }
}

void PublicDataScreen::DrawKospiChart()
{
    const InvestmentDate& inv = m_state->investDate;

    ImGui::Text("기준 날짜: %s   (이 시점부터 1년간 투자됩니다)",
        inv.baseDate.c_str());
    ImGui::Separator();

    if (!inv.historyKospi.empty()) {
        std::vector<float> xs(inv.historyKospi.size());
        std::vector<float> ys(inv.historyKospi.size());
        std::vector<float> br(inv.historyBondRate.size());

        for (int i = 0; i < (int)inv.historyDates.size(); i++) {
            int year = std::stoi(inv.historyDates[i].substr(0, 4));
            int month = std::stoi(inv.historyDates[i].substr(5, 2));
            int day = std::stoi(inv.historyDates[i].substr(8, 2));
            xs[i] = (float)(year + (month - 1) / 12.0 + (day - 1) / 365.0);
            ys[i] = static_cast<float>(inv.historyKospi[i]);
            if (i < (int)inv.historyBondRate.size())
                br[i] = static_cast<float>(inv.historyBondRate[i]);
        }

        if (ImPlot::BeginPlot("KOSPI 과거 5년 추이", ImVec2(-1, 280))) {
            ImPlot::SetupAxes("연도", "지수");
            ImPlot::SetupAxisFormat(ImAxis_X1, "%.0f");
            ImPlot::PlotLine("KOSPI", xs.data(), ys.data(), (int)xs.size());
            ImPlot::EndPlot();
        }

        if (ImPlot::BeginPlot("국고채 5년 금리 추이", ImVec2(-1, 280))) {
            ImPlot::SetupAxes("연도", "금리(%)");
            ImPlot::SetupAxisFormat(ImAxis_X1, "%.0f");
            ImPlot::PlotLine("금리", xs.data(), br.data(), (int)xs.size());
            ImPlot::EndPlot();
        }
    }
}

void PublicDataScreen::DrawInsuranceInfo()
{
    ImGui::Text("[ 이번 게임 보험금 정보 ]");
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("사고 발생 시 지급 보험금:");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1, 1, 0, 1), "10,000,000 원");
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1),
        "모든 회사에 동일하게 적용됩니다.");
}