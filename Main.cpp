#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include "NetworkServer.h"
#include "GameSession.h"
#include "ServerUI.h"
#include "../InsuranceLib/Packet.h"

// ── DX11 전역 변수 ─────────────────────────────────────────────
static ID3D11Device*            g_pd3dDevice    = nullptr;
static ID3D11DeviceContext*     g_pd3dContext   = nullptr;
static IDXGISwapChain*          g_pSwapChain    = nullptr;
static ID3D11RenderTargetView*  g_pRTV          = nullptr;

// ── 전역 게임 객체 ─────────────────────────────────────────────
static NetworkServer  g_server;
static GameSession*   g_session = nullptr;
static ServerUI*      g_ui      = nullptr;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    switch (msg) {
        case WM_SIZE:
            if (g_pd3dDevice && wParam != SIZE_MINIMIZED) {
                // 스왑체인 리사이즈
                if (g_pRTV) { g_pRTV->Release(); g_pRTV = nullptr; }
                g_pSwapChain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
                ID3D11Texture2D* buf = nullptr;
                g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&buf));
                g_pd3dDevice->CreateRenderTargetView(buf, nullptr, &g_pRTV);
                buf->Release();
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount                        = 2;
    sd.BufferDesc.Format                  = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator   = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags                              = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage                        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow                       = hWnd;
    sd.SampleDesc.Count                   = 1;
    sd.Windowed                           = TRUE;
    sd.SwapEffect                         = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        levels, 2, D3D11_SDK_VERSION,
        &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dContext);
    if (FAILED(hr)) return false;

    ID3D11Texture2D* buf = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&buf));
    g_pd3dDevice->CreateRenderTargetView(buf, nullptr, &g_pRTV);
    buf->Release();
    return true;
}

void CleanupDevice()
{
    if (g_pRTV)      { g_pRTV->Release();      g_pRTV      = nullptr; }
    if (g_pSwapChain){ g_pSwapChain->Release(); g_pSwapChain= nullptr; }
    if (g_pd3dContext){g_pd3dContext->Release();g_pd3dContext= nullptr;}
    if (g_pd3dDevice) {g_pd3dDevice->Release(); g_pd3dDevice = nullptr;}
}

// ── 패킷 수신 처리 ────────────────────────────────────────────────
void OnPacketReceived(int playerId, const PacketHeader* header, int size)
{
    switch (header->type) {
        case PacketType::C2S_JOIN: {
            auto* pkt = reinterpret_cast<const PKT_C2S_Join*>(header);
            g_session->OnPlayerJoin(playerId, pkt->companyName, pkt->ceoName);
            break;
        }
        case PacketType::C2S_READY: {
            g_session->OnPlayerReady(playerId);
            break;
        }
        case PacketType::C2S_SUBMIT_INPUT: {
            auto* pkt = reinterpret_cast<const PKT_C2S_SubmitInput*>(header);
            g_session->OnInputSubmit(playerId, *pkt);
            break;
        }
        default:
            break;
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
    // 윈도우 생성
    WNDCLASSEXW wc{ sizeof(WNDCLASSEXW), CS_CLASSDC, WndProc, 0, 0,
        GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr,
        L"InsuranceServer", nullptr };
    RegisterClassExW(&wc);

    HWND hWnd = CreateWindowW(L"InsuranceServer",
        L"보험회사 경영 대전 - 서버",
        WS_OVERLAPPEDWINDOW,
        100, 100, 1100, 700,
        nullptr, nullptr, wc.hInstance, nullptr);

    if (!CreateDeviceD3D(hWnd)) { CleanupDevice(); return 1; }

    ShowWindow(hWnd, SW_SHOWDEFAULT);
    UpdateWindow(hWnd);

    // ImGui 초기화
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().FontGlobalScale = 1.2f;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hWnd);
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\malgun.ttf", 15.0f,
        nullptr, io.Fonts->GetGlyphRangesKorean());
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dContext);

    // 게임 객체 초기화
    g_session = new GameSession(&g_server);
    g_ui      = new ServerUI(g_session);

    g_server.SetPacketCallback(OnPacketReceived);
    g_server.Start(GameConst::SERVER_PORT);

    // 메인 루프
    const float clearColor[4] = { 0.1f, 0.1f, 0.15f, 1.0f };
    MSG msg{};
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }

        g_server.Update();
        g_session->Update();

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        g_ui->Render();

        ImGui::Render();
        g_pd3dContext->OMSetRenderTargets(1, &g_pRTV, nullptr);
        g_pd3dContext->ClearRenderTargetView(g_pRTV, clearColor);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(1, 0);
    }

    // 정리
    delete g_ui;
    delete g_session;
    g_server.Stop();

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDevice();
    DestroyWindow(hWnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}
