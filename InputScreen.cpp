#include "InputScreen.h"
#include "imgui.h"
#include <cstring>

static std::string FmtComma(double val)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "%.0f", val);
    std::string s(buf);
    int pos = (int)s.length() - 3;
    while (pos > 0) { s.insert(pos, ","); pos -= 3; }
    return s;
}


InputScreen::InputScreen(ClientState* state, NetworkClient* net)
    : m_state(state), m_net(net)
{
}

void InputScreen::ResetForNewRound()
{
    m_state->submitted = false;
}

void InputScreen::CalcGrossPremium()
{
    double expRatio = m_expenseRatio / 100.0;
    for (int g = 0; g < 2; g++)
        for (int a = 0; a < 6; a++)
            m_grossPremium[g][a] = m_netPremium[g][a] * (1.0 + expRatio);
}

void InputScreen::DrawPremiumTable()
{
    const char* agelbl[6] = { "20대","30대","40대","50대","60대","70대" };

    ImGui::TextColored(ImVec4(1, 1, 0, 1), "[ 위험보험료 입력 (원) ]");
    ImGui::TextDisabled("사고자료를 참고하여 성별/연령대별 위험보험료를 직접 계산 후 입력하세요.");
    ImGui::Spacing();

    ImGui::BeginTable("netPremium", 7,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("구분");
    for (int a = 0; a < 6; a++)
        ImGui::TableSetupColumn(agelbl[a]);
    ImGui::TableHeadersRow();

    const char* genderLabel[2] = { "남자", "여자" };
    for (int g = 0; g < 2; g++) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("%s", genderLabel[g]);
        for (int a = 0; a < 6; a++) {
            ImGui::TableSetColumnIndex(a + 1);
            ImGui::SetNextItemWidth(-1);
            char label[16];
            snprintf(label, sizeof(label), "##np%d%d", g, a);
            ImGui::InputInt(label, &m_netPremium[g][a], 0, 0);
            if (m_netPremium[g][a] < 0) m_netPremium[g][a] = 0;
            ImGui::Text("%s", FmtComma(m_netPremium[g][a]).c_str());
        }
    }
    ImGui::EndTable();
}

void InputScreen::DrawGrossTable()
{
    const char* agelbl[6] = { "20대","30대","40대","50대","60대","70대" };

    CalcGrossPremium();

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0, 1, 0.5f, 1), "[ 영업보험료 자동 계산 (원) ]");
    ImGui::TextDisabled("영업보험료 = 위험보험료 × (1 + 사업비율)");
    ImGui::Spacing();

    ImGui::BeginTable("grossPremium", 7,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
    ImGui::TableSetupColumn("구분");
    for (int a = 0; a < 6; a++)
        ImGui::TableSetupColumn(agelbl[a]);
    ImGui::TableHeadersRow();

    const char* genderLabel[2] = { "남자", "여자" };
    for (int g = 0; g < 2; g++) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("%s", genderLabel[g]);
        for (int a = 0; a < 6; a++) {
            ImGui::TableSetColumnIndex(a + 1);
            ImGui::Text("%s", FmtComma(m_grossPremium[g][a]).c_str());
        }
    }
    ImGui::EndTable();
}

void InputScreen::DrawOtherInputs()
{
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(1, 1, 0, 1), "[ 사업비 및 투자 비중 입력 ]");
    ImGui::TextDisabled("0~100 사이의 정수를 입력하세요.");
    ImGui::Spacing();

    ImGui::Text("① 사업비율 (%%):");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::InputInt("##exp", &m_expenseRatio, 1, 5);
    if (m_expenseRatio < 0)   m_expenseRatio = 0;
    if (m_expenseRatio > 100) m_expenseRatio = 100;
    ImGui::SameLine();
    ImGui::TextDisabled("위험보험료의 몇 %%를 사업비로 책정할지");

    ImGui::Spacing();
    ImGui::Text("② 수수료율 (%%) (사업비 대비):");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::InputInt("##comm", &m_commissionRatio, 1, 5);
    if (m_commissionRatio < 0)   m_commissionRatio = 0;
    if (m_commissionRatio > 100) m_commissionRatio = 100;
    ImGui::SameLine();
    ImGui::TextDisabled("사업비의 몇 %%를 수수료로 지급할지");

    ImGui::Spacing();
    ImGui::Text("③ 광고비율 (%%) (사업비 대비):");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::InputInt("##ad", &m_advertisingRatio, 1, 5);
    if (m_advertisingRatio < 0)   m_advertisingRatio = 0;
    if (m_advertisingRatio > 100) m_advertisingRatio = 100;
    ImGui::SameLine();
    ImGui::TextDisabled("사업비의 몇 %%를 광고비로 사용할지");

    ImGui::Spacing();
    ImGui::Text("④ 주식 투자 비중 (%%):");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::InputInt("##stock", &m_stockRatio, 1, 5);
    if (m_stockRatio < 0)   m_stockRatio = 0;
    if (m_stockRatio > 100) m_stockRatio = 100;
    ImGui::SameLine();
    ImGui::Text("주식 %d%% / 채권 %d%%", m_stockRatio, 100 - m_stockRatio);
    ImGui::TextDisabled("자본금과 사업비를 제외한 위험보험료가 투자됩니다");
}

void InputScreen::Render()
{
    ImGui::TextColored(ImVec4(1, 1, 0, 1),
        "[ 라운드 %d / %d  -  의사결정 입력 ]",
        m_state->currentRound, m_state->totalRounds);
    ImGui::Text("현재 자본금: %.2f억", m_state->myCapital / 1e8);
    ImGui::Separator();

    if (m_state->submitted) {
        ImGui::TextColored(ImVec4(0, 1, 0.5f, 1),
            "✓ 제출 완료. 다른 플레이어를 기다리는 중...");
        ImGui::Text("제출 현황: %d / %d",
            m_state->submittedCount, m_state->totalPlayerCount);
        return;
    }

    // 탭으로 분리
    if (ImGui::BeginTabBar("InputTabs")) {
        if (ImGui::BeginTabItem("위험보험료 입력")) {
            DrawPremiumTable();
            DrawGrossTable();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("사업비 / 투자 비중")) {
            DrawOtherInputs();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("확인 및 제출", ImVec2(200, 45))) {
        double netPrem[2][6];
        for (int g = 0; g < 2; g++)
            for (int a = 0; a < 6; a++)
                netPrem[g][a] = static_cast<double>(m_netPremium[g][a]);

        m_net->SendInput(
            m_state->currentRound,
            netPrem,
            m_expenseRatio / 100.0,
            m_commissionRatio / 100.0,
            m_advertisingRatio / 100.0,
            m_stockRatio / 100.0);
        m_state->submitted = true;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("제출 후에는 수정할 수 없습니다.");
}