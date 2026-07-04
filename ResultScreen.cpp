#include "ResultScreen.h"
#include "imgui.h"
#include "implot.h"
#include <algorithm>
#include <cstdio>

static std::string FmtComma(double val)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "%.0f", val);
    std::string s(buf);
    int pos = (int)s.length() - 3;
    while (pos > 0) { s.insert(pos, ","); pos -= 3; }
    return s;
}


ResultScreen::ResultScreen(ClientState* state) : m_state(state) {}

char* ResultScreen::FmtBillion(double val, char* buf, int sz)
{
    snprintf(buf, sz, "%.2f억", val / 1e8);
    return buf;
}

void ResultScreen::Render() { DrawPublicResult(); }
void ResultScreen::RenderPrivate() { DrawPrivateResult(); }

// ── 전체 공개 결과 ────────────────────────────────────────────
void ResultScreen::DrawPublicResult()
{
    ImGui::TextColored(ImVec4(0, 1, 1, 1),
        "[ 라운드 %d 결과 - 전체 공개 ]", m_state->currentRound);

    const auto& results = m_state->roundResults;
    if (results.empty()) { ImGui::Text("데이터 수신 대기 중..."); return; }

    ImGui::Separator();

    // 결과 요약 테이블 (V1: 손익 3분류)
    float rowH = ImGui::GetTextLineHeightWithSpacing();
    float tblH = rowH * ((int)results.size() + 1) + 8;
    ImGui::BeginTable("result", 7,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg,
        ImVec2(0, tblH));
    ImGui::TableSetupColumn("순위");
    ImGui::TableSetupColumn("회사명");
    ImGui::TableSetupColumn("위험률차손익");
    ImGui::TableSetupColumn("사업비차손익");
    ImGui::TableSetupColumn("투자손익");
    ImGui::TableSetupColumn("총손익");
    ImGui::TableSetupColumn("자본금");
    ImGui::TableHeadersRow();

    char buf[64];
    for (const auto& r : results) {
        bool isMe = (r.companyId == m_state->myPlayerId);
        ImGui::TableNextRow();
        if (isMe) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
            ImGui::GetColorU32(ImVec4(0, 0.3f, 0.5f, 0.5f)));

        ImGui::TableSetColumnIndex(0); ImGui::Text("%d위", r.rank);
        ImGui::TableSetColumnIndex(1);
        if (isMe) ImGui::TextColored(ImVec4(1, 1, 0, 1), "%s ◀", r.companyName);
        else       ImGui::Text("%s", r.companyName);

        ImGui::TableSetColumnIndex(2);
        ImVec4 c1 = r.underwritingProfitTotal >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
        ImGui::TextColored(c1, "%s", FmtBillion(r.underwritingProfitTotal, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(3);
        ImVec4 c2 = r.expenseProfit >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
        ImGui::TextColored(c2, "%s", FmtBillion(r.expenseProfit, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(4);
        ImGui::Text("%s", FmtBillion(r.investmentReturn, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(5);
        ImVec4 c3 = r.totalProfit >= 0 ? ImVec4(0, 1, 0.5f, 1) : ImVec4(1, 0.3f, 0.3f, 1);
        ImGui::TextColored(c3, "%s", FmtBillion(r.totalProfit, buf, sizeof(buf)));

        ImGui::TableSetColumnIndex(6);
        ImGui::Text("%s", FmtBillion(r.capital, buf, sizeof(buf)));
    }
    ImGui::EndTable();

    DrawCapitalHistory();
}

// ── 자본금 추이 차트 ──────────────────────────────────────────
void ResultScreen::DrawCapitalHistory()
{
    if (m_state->myHistory.empty()) return;

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0, 1), "[ 내 자본금 추이 ]");

    std::vector<float> xs, ys;
    xs.push_back(0.0f);
    ys.push_back(static_cast<float>(GameConst::INITIAL_CAPITAL / 1e8));
    for (int i = 0; i < (int)m_state->myHistory.size(); i++) {
        xs.push_back(static_cast<float>(i + 1));
        ys.push_back(static_cast<float>(m_state->myHistory[i].capital / 1e8));
    }

    if (ImPlot::BeginPlot("자본금 추이 (억원)", ImVec2(-1, 200))) {
        ImPlot::SetupAxes("라운드", "자본금(억)");
        ImPlot::SetupAxisLimits(ImAxis_X1, 0, GameConst::MAX_ROUNDS, ImPlotCond_Always);
        ImPlot::SetupAxisTicks(ImAxis_X1, 0, GameConst::MAX_ROUNDS, GameConst::MAX_ROUNDS + 1);
        ImPlot::PlotLine(m_state->myCompanyName.c_str(),
            xs.data(), ys.data(), (int)xs.size());
        ImPlot::EndPlot();
    }
}

// ── 개인 전용 결과 (V1: 계약자/사고 현황 표 + 그래프) ─────────
void ResultScreen::DrawPrivateResult()
{
    ImGui::TextColored(ImVec4(1, 0.8f, 0, 1),
        "[ 라운드 %d  -  개인 전용 데이터 ]", m_state->currentRound);
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1),
        "이 데이터는 본인에게만 표시됩니다.");
    ImGui::Separator();

    const char* agelbl[6] = { "20대","30대","40대","50대","60대","70대" };
    char buf[64];

    // ── 이번 라운드 표 ────────────────────────────────────
    ImGui::TextColored(ImVec4(0, 1, 1, 1), "[ 이번 라운드 ]");
    ImGui::BeginTable("thisRound", 6,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("연령대/성별");
    ImGui::TableSetupColumn("계약자수");
    ImGui::TableSetupColumn("영업보험료");
    ImGui::TableSetupColumn("사고건수");
    ImGui::TableSetupColumn("사고보험금");
    ImGui::TableSetupColumn("수익");
    ImGui::TableHeadersRow();

    int totalPol = 0, totalAcc = 0;
    double totalRevenue = 0;

    for (int a = 0; a < 6; a++) {
        for (int g = 0; g < 2; g++) {
            const auto& d = m_state->privateData[g][a];
            double revenue = d.premiumIncome - d.claimsPaid;

            totalPol += d.policyholderCount;
            totalAcc += d.accidentCount;
            totalRevenue += revenue;

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s %s", agelbl[a], g == 0 ? "남" : "여");
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%d", d.policyholderCount);
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%s 원", FmtComma(d.grossPremiumPerPerson).c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%d", d.accidentCount);
            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%s", FmtBillion(d.claimsPaid, buf, sizeof(buf)));
            ImGui::TableSetColumnIndex(5);
            ImVec4 rc = revenue >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(rc, "%s", FmtBillion(revenue, buf, sizeof(buf)));
        }
    }

    // 총합 행
    ImGui::TableNextRow();
    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
        ImGui::GetColorU32(ImVec4(0.2f, 0.2f, 0.2f, 1)));
    ImGui::TableSetColumnIndex(0); ImGui::Text("총합");
    ImGui::TableSetColumnIndex(1); ImGui::Text("%d", totalPol);
    ImGui::TableSetColumnIndex(2); ImGui::Text("-");
    ImGui::TableSetColumnIndex(3); ImGui::Text("%d", totalAcc);
    ImGui::TableSetColumnIndex(4); ImGui::Text("-");
    ImGui::TableSetColumnIndex(5);
    ImVec4 tc = totalRevenue >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
    ImGui::TextColored(tc, "%s", FmtBillion(totalRevenue, buf, sizeof(buf)));
    ImGui::EndTable();

    ImGui::Spacing();

    // ── 누적 라운드 표 ────────────────────────────────────
    ImGui::TextColored(ImVec4(0, 1, 1, 1), "[ 누적 라운드 ]");

    if (!m_state->allRoundHistory.empty()) {
        const auto& lastRound = m_state->allRoundHistory.back();
        int companyCount = (int)lastRound.size();
        int colCount = 1 + companyCount;

        ImGui::BeginTable("cumRound", colCount,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
        ImGui::TableSetupColumn("구분");
        for (const auto& r : lastRound)
            ImGui::TableSetupColumn(r.companyName);
        ImGui::TableHeadersRow();

        // 누적 합계 계산
        std::vector<double> cumInsurance(companyCount, 0);
        std::vector<double> cumInvestment(companyCount, 0);
        std::vector<double> cumTotal(companyCount, 0);

        for (const auto& roundData : m_state->allRoundHistory) {
            for (int ci = 0; ci < (int)roundData.size(); ci++) {
                cumInsurance[ci] += roundData[ci].underwritingProfitTotal;
                cumInvestment[ci] += roundData[ci].investmentReturn;
                cumTotal[ci] += roundData[ci].totalProfit;
            }
        }

        // 이번 라운드 값
        auto DrawRow = [&](const char* label, auto getter, bool isColor) {
            // 이번 라운드 행
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s", label);
            for (int ci = 0; ci < companyCount; ci++) {
                double val = getter(lastRound[ci]);
                ImGui::TableSetColumnIndex(ci + 1);
                if (isColor) {
                    ImVec4 c = val >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
                    ImGui::TextColored(c, "%s", FmtBillion(val, buf, sizeof(buf)));
                }
                else {
                    ImGui::Text("%s", FmtBillion(val, buf, sizeof(buf)));
                }
            }

            // 누적 행
            ImGui::TableNextRow();
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
                ImGui::GetColorU32(ImVec4(0.15f, 0.15f, 0.25f, 1)));
            ImGui::TableSetColumnIndex(0);
            ImGui::TextDisabled("  └ 누적");
            };

        // 보험수익
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0); ImGui::Text("보험수익");
        for (int ci = 0; ci < companyCount; ci++) {
            double val = lastRound[ci].underwritingProfitTotal;
            ImGui::TableSetColumnIndex(ci + 1);
            ImVec4 c = val >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(c, "%s", FmtBillion(val, buf, sizeof(buf)));
        }
        ImGui::TableNextRow();
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
            ImGui::GetColorU32(ImVec4(0.15f, 0.15f, 0.25f, 1)));
        ImGui::TableSetColumnIndex(0); ImGui::TextDisabled("  └ 누적");
        for (int ci = 0; ci < companyCount; ci++) {
            ImGui::TableSetColumnIndex(ci + 1);
            ImVec4 c = cumInsurance[ci] >= 0 ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(c, "%s", FmtBillion(cumInsurance[ci], buf, sizeof(buf)));
        }

        // 투자수익
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0); ImGui::Text("투자수익");
        for (int ci = 0; ci < companyCount; ci++) {
            double val = lastRound[ci].investmentReturn;
            ImGui::TableSetColumnIndex(ci + 1);
            ImGui::Text("%s", FmtBillion(val, buf, sizeof(buf)));
        }
        ImGui::TableNextRow();
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
            ImGui::GetColorU32(ImVec4(0.15f, 0.15f, 0.25f, 1)));
        ImGui::TableSetColumnIndex(0); ImGui::TextDisabled("  └ 누적");
        for (int ci = 0; ci < companyCount; ci++) {
            ImGui::TableSetColumnIndex(ci + 1);
            ImGui::Text("%s", FmtBillion(cumInvestment[ci], buf, sizeof(buf)));
        }

        // 총합수익
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0); ImGui::Text("총합수익");
        for (int ci = 0; ci < companyCount; ci++) {
            double val = lastRound[ci].totalProfit;
            ImGui::TableSetColumnIndex(ci + 1);
            ImVec4 c = val >= 0 ? ImVec4(0, 1, 0.5f, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(c, "%s", FmtBillion(val, buf, sizeof(buf)));
        }
        ImGui::TableNextRow();
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
            ImGui::GetColorU32(ImVec4(0.15f, 0.15f, 0.25f, 1)));
        ImGui::TableSetColumnIndex(0); ImGui::TextDisabled("  └ 누적");
        for (int ci = 0; ci < companyCount; ci++) {
            ImGui::TableSetColumnIndex(ci + 1);
            ImVec4 c = cumTotal[ci] >= 0 ? ImVec4(0, 1, 0.5f, 1) : ImVec4(1, 0.3f, 0.3f, 1);
            ImGui::TextColored(c, "%s", FmtBillion(cumTotal[ci], buf, sizeof(buf)));
        }

        // MS
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0); ImGui::Text("MS (계약자수)");
        for (int ci = 0; ci < companyCount; ci++) {
            int ms = 0;
            for (int g2 = 0; g2 < 2; g2++)
                for (int a2 = 0; a2 < 6; a2++)
                    ms += lastRound[ci].stats[g2][a2].policyholderCount;
            ImGui::TableSetColumnIndex(ci + 1);
            ImGui::Text("%d", ms);
        }

        ImGui::EndTable();

        // DrawRow 람다는 사용 안 하므로 제거해도 됩니다
    }

    ImGui::Spacing();

    // ── 그래프 ───────────────────────────────────────────
    std::vector<double> dxs = { 0,1,2,3,4,5 };
    std::vector<double> dxsM = { -0.22,0.78,1.78,2.78,3.78,4.78 };
    std::vector<double> dxsF = { 0.22,1.22,2.22,3.22,4.22,5.22 };

    std::vector<double> malePol(6), femalePol(6);
    std::vector<double> maleAcc(6), femaleAcc(6);
    for (int a = 0; a < 6; a++) {
        malePol[a] = m_state->privateData[0][a].policyholderCount;
        femalePol[a] = m_state->privateData[1][a].policyholderCount;
        maleAcc[a] = m_state->privateData[0][a].accidentCount;
        femaleAcc[a] = m_state->privateData[1][a].accidentCount;
    }

    // 계약자 분포 - 막대 그래프
    ImGui::Text("계약자 분포 (연령대/성별)");
    if (ImPlot::BeginPlot("계약자 분포", ImVec2(-1, 220))) {
        ImPlot::SetupAxis(ImAxis_X1, "연령대");
        ImPlot::SetupAxis(ImAxis_Y1, "건", ImPlotAxisFlags_AutoFit);
        ImPlot::SetupAxisTicks(ImAxis_X1, dxs.data(), 6, agelbl);
        ImPlotSpec specM; specM.FillColor = ImVec4(0.2f, 0.5f, 1.0f, 1.0f);
        ImPlot::PlotBars("남 계약자", dxsM.data(), malePol.data(), 6, 0.35, specM);
        ImPlotSpec specF; specF.FillColor = ImVec4(1.0f, 0.5f, 0.2f, 1.0f);
        ImPlot::PlotBars("여 계약자", dxsF.data(), femalePol.data(), 6, 0.35, specF);
        ImPlot::EndPlot();
    }

    ImGui::Spacing();

    // 사고 분포 - 꺾은선 그래프
    std::vector<double> ageIdx = { 0,1,2,3,4,5 };
    ImGui::Text("사고 분포 (연령대/성별)");
    if (ImPlot::BeginPlot("사고 분포", ImVec2(-1, 220))) {
        ImPlot::SetupAxis(ImAxis_X1, "연령대");
        ImPlot::SetupAxis(ImAxis_Y1, "건", ImPlotAxisFlags_AutoFit);
        ImPlot::SetupAxisTicks(ImAxis_X1, dxs.data(), 6, agelbl);
        ImPlot::PlotLine("남 사고", ageIdx.data(), maleAcc.data(), 6);
        ImPlot::PlotLine("여 사고", ageIdx.data(), femaleAcc.data(), 6);
        ImPlot::EndPlot();
    }
}