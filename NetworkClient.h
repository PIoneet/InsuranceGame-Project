#pragma once
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <functional>
#include <atomic>
#include "../InsuranceLib/Packet.h"
#include "../InsuranceLib/GameTypes.h"

#pragma comment(lib, "ws2_32.lib")

using ClientPacketCallback = std::function<void(const PacketHeader*, int)>;

class NetworkClient
{
public:
    NetworkClient();
    ~NetworkClient();

    bool Connect(const char* ip, int port);
    void Disconnect();
    void Update();

    bool Send(const void* data, int size);
    void SetCallback(ClientPacketCallback cb) { m_callback = cb; }
    bool IsConnected() const { return m_connected; }

    // ── 편의 함수 ──────────────────────────────────────────
    void SendJoin(const char* companyName, const char* ceoName); // V1: ceoName 추가
    void SendReady();
    void SendInput(int round,
        double netPremium[2][6],   // 위험보험료 12개
        double expenseRatio,        // 사업비율
        double commissionRatio,     // 수수료율
        double advertisingRatio,    // 광고비율
        double stockRatio);         // 주식비중

private:
    SOCKET               m_sock;
    std::atomic<bool>    m_connected;
    ClientPacketCallback m_callback;
    char                 m_recvBuf[GameConst::RECV_BUFFER_SIZE];
    int                  m_recvLen;

    void ProcessRecv();
};