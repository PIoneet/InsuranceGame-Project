#include "LobbyScreen.h"
#include "imgui.h"
#include "TextureLoader.h"
#include <cstring>

LobbyScreen::LobbyScreen(ClientState* state, NetworkClient* net)
    : m_state(state), m_net(net)
{
}

void LobbyScreen::DrawImagePreview()
{
    if (strlen(m_companyName) == 0 && strlen(m_ceoName) == 0) return;

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // 부드러운 경계의 사각형 채우기 (가장자리 페더링)
    auto DrawSoftRect = [](ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 col, float feather) {
        // 중심부 단색
        dl->AddRectFilled(
            ImVec2(min.x + feather, min.y + feather),
            ImVec2(max.x - feather, max.y - feather), col);
        // 가장자리 그라데이션 (4변)
        ImU32 colTransparent = col & 0x00FFFFFF;
        // 상단
        dl->AddRectFilledMultiColor(
            ImVec2(min.x, min.y), ImVec2(max.x, min.y + feather),
            colTransparent, colTransparent, col, col);
        // 하단
        dl->AddRectFilledMultiColor(
            ImVec2(min.x, max.y - feather), ImVec2(max.x, max.y),
            col, col, colTransparent, colTransparent);
        // 좌측
        dl->AddRectFilledMultiColor(
            ImVec2(min.x, min.y), ImVec2(min.x + feather, max.y),
            colTransparent, col, col, colTransparent);
        // 우측
        dl->AddRectFilledMultiColor(
            ImVec2(max.x - feather, min.y), ImVec2(max.x, max.y),
            col, colTransparent, colTransparent, col);
    };

    float availWidth = ImGui::GetContentRegionAvail().x;
    float halfWidth = (availWidth - 20.0f) / 2.0f;

    // ── 사장실 미리보기 (왼쪽) ───────────────────────────
    if (m_state->texOffice && m_state->texOffice->loaded) {
        auto& tex = *m_state->texOffice;
        float scale = halfWidth / (float)tex.width;
        float dispW = tex.width  * scale;
        float dispH = tex.height * scale;

        ImVec2 imgPos = ImGui::GetCursorScreenPos();
        ImGui::Image((ImTextureID)tex.srv, ImVec2(dispW, dispH));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        float sx = dispW / 1536.0f;
        float sy = dispH / 1024.0f;

        // 현판 텍스트 영역만 (로고 제외): x=820~1000, y=130~230
        if (strlen(m_companyName) > 0) {
            ImVec2 rMin = ImVec2(imgPos.x + 760*sx, imgPos.y + 110*sy);
            ImVec2 rMax = ImVec2(imgPos.x + 1000*sx, imgPos.y + 240*sy);
            DrawSoftRect(dl, rMin, rMax, IM_COL32(244,238,228,255), 6.0f*sx);

            std::string companyText = std::string(m_companyName) + "보험";
            ImVec2 center = ImVec2((rMin.x+rMax.x)/2, (rMin.y+rMax.y)/2);
            ImVec2 ts = ImGui::CalcTextSize(companyText.c_str());
            dl->AddText(ImVec2(center.x - ts.x/2, center.y - ts.y/2),
                IM_COL32(25,55,130,255), companyText.c_str());
        }

        // 명패 이름 영역만 (대표이사 유지): x=600~870, y=665~730
        if (strlen(m_ceoName) > 0) {
            ImVec2 rMin = ImVec2(imgPos.x + 690*sx, imgPos.y + 675*sy);
            ImVec2 rMax = ImVec2(imgPos.x + 890*sx, imgPos.y + 780*sy);
            DrawSoftRect(dl, rMin, rMax, IM_COL32(15,15,15,255), 5.0f*sx);

            ImVec2 center = ImVec2((rMin.x+rMax.x)/2, (rMin.y+rMax.y)/2);
            ImVec2 ts = ImGui::CalcTextSize(m_ceoName);
            dl->AddText(ImVec2(center.x - ts.x/2, center.y - ts.y/2),
                IM_COL32(220,180,80,255), m_ceoName);
        }

        ImGui::SameLine(0, 20);
    }

    // ── 빌딩 미리보기 (오른쪽) ───────────────────────────
    if (m_state->texBuilding && m_state->texBuilding->loaded) {
        auto& tex = *m_state->texBuilding;
        float scale = halfWidth / (float)tex.width;
        float dispW = tex.width  * scale;
        float dispH = tex.height * scale;

        ImVec2 imgPos = ImGui::GetCursorScreenPos();
        ImGui::Image((ImTextureID)tex.srv, ImVec2(dispW, dispH));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        float sx = dispW / 1024.0f;
        float sy = dispH / 1536.0f;

        // 빌딩 텍스트 영역만 (로고 제외): x=480~700, y=140~210
        if (strlen(m_companyName) > 0) {
            ImVec2 rMin = ImVec2(imgPos.x + 480*sx, imgPos.y + 120*sy);
            ImVec2 rMax = ImVec2(imgPos.x + 640*sx, imgPos.y + 184*sy);
            DrawSoftRect(dl, rMin, rMax, IM_COL32(232,232,228,255), 6.0f*sx);

            std::string holdingText = std::string(m_companyName) + "산업";
            ImVec2 center = ImVec2((rMin.x+rMax.x)/2, (rMin.y+rMax.y)/2);
            ImVec2 ts = ImGui::CalcTextSize(holdingText.c_str());
            dl->AddText(ImVec2(center.x - ts.x/2, center.y - ts.y/2),
                IM_COL32(25,55,130,255), holdingText.c_str());
        }
    }
}

void LobbyScreen::Render()
{
    if (!m_state->connected) {

        // ── 환영 문구 ─────────────────────────────────────────
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "보험시에 오신 것을 환영합니다");
        ImGui::Spacing();
        ImGui::TextWrapped(
            "보험시는 인구 십만명의 활기찬 도시입니다.\n"
            "이 도시에서는 주민들의 복지를 위해서 생명보험을 도입하려고 합니다.\n"
            "1년 정기보험으로 사망시 1천만원을 받는 보험을 만들어서 주민들이 사고에 대비하고자 합니다.\n"
            "여러분들은 생명보험회사를 설립하여 보험시장에 참여해 주시면 감사하겠습니다.");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // ── 접속 전 입력 ──────────────────────────────────────
        ImGui::Text("서버 IP:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(200);
        ImGui::InputText("##ip", m_serverIP, sizeof(m_serverIP));

        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::Spacing();

        ImGui::Spacing();
        ImGui::Text("회사명:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(200);
        ImGui::InputText("##name", m_companyName, sizeof(m_companyName));

        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::Spacing();


        ImGui::Text("대표자:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(200);
        ImGui::InputText("##ceo", m_ceoName, sizeof(m_ceoName));

        ImGui::Spacing();
        if (ImGui::Button("접속", ImVec2(120, 36))) {
            if (strlen(m_companyName) == 0) {
                m_statusMsg = "회사명을 입력해주세요.";
            }
            else if (strlen(m_ceoName) == 0) {
                m_statusMsg = "대표자명을 입력해주세요.";
            }
            else {
                if (m_net->Connect(m_serverIP, GameConst::SERVER_PORT)) {
                    m_net->SendJoin(m_companyName, m_ceoName);
                    m_state->myCompanyName = m_companyName;
                    m_state->myCeoName = m_ceoName;
                    m_statusMsg = "접속 중...";
                }
                else {
                    m_statusMsg = "서버 접속 실패. IP를 확인해주세요.";
                }
            }
        }
        if (!m_statusMsg.empty())
            ImGui::TextColored(ImVec4(1, 0.5f, 0.5f, 1), "%s", m_statusMsg.c_str());

        DrawImagePreview();  // ← 추가
    }
    else {
        // ── 접속 후 로비 ─────────────────────────────────────
        ImGui::TextColored(ImVec4(0, 1, 0.5f, 1),
            "접속됨  |  회사명: %s  |  대표: %s  |  ID: %d",
            m_state->myCompanyName.c_str(),
            m_state->myCeoName.c_str(),
            m_state->myPlayerId);
        ImGui::Spacing();

        ImGui::Text("[ 현재 접속 플레이어 ]");
        ImGui::BeginTable("lobby_players", 4,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
        ImGui::TableSetupColumn("ID");
        ImGui::TableSetupColumn("회사명");
        ImGui::TableSetupColumn("대표자명");
        ImGui::TableSetupColumn("상태");
        ImGui::TableHeadersRow();

        for (const auto& p : m_state->playerList) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::Text("%d", p.playerId);
            ImGui::TableSetColumnIndex(1); ImGui::Text("%s", p.companyName);
            ImGui::TableSetColumnIndex(2); ImGui::Text("%s", p.ceoName);
            ImGui::TableSetColumnIndex(3);
            if (p.isReady) ImGui::TextColored(ImVec4(0, 1, 0, 1), "준비완료");
            else           ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "대기중");
        }
        ImGui::EndTable();

        ImGui::Spacing();
        if (ImGui::Button("준비 완료", ImVec2(150, 36)))
            m_net->SendReady();

        ImGui::Spacing();
        ImGui::TextDisabled("서버 운영자가 게임을 시작하면 자동으로 진행됩니다.");
    }
}