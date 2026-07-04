#include "NetworkClient.h"
#include <cstdio>
#include <cstring>

NetworkClient::NetworkClient()
    : m_sock(INVALID_SOCKET), m_connected(false), m_recvLen(0)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
}

NetworkClient::~NetworkClient()
{
    Disconnect();
    WSACleanup();
}

bool NetworkClient::Connect(const char* ip, int port)
{
    m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_sock == INVALID_SOCKET) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<u_short>(port));
    inet_pton(AF_INET, ip, &addr.sin_addr);

    if (connect(m_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
        return false;
    }

    u_long mode = 1;
    ioctlsocket(m_sock, FIONBIO, &mode);

    m_connected = true;
    m_recvLen = 0;
    printf("[Client] 서버 연결 성공: %s:%d\n", ip, port);
    return true;
}

void NetworkClient::Disconnect()
{
    if (m_sock != INVALID_SOCKET) {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
    }
    m_connected = false;
}

void NetworkClient::Update()
{
    if (!m_connected) return;

    int avail = GameConst::RECV_BUFFER_SIZE - m_recvLen;
    int received = recv(m_sock, m_recvBuf + m_recvLen, avail, 0);

    if (received == 0) { Disconnect(); return; }
    if (received == SOCKET_ERROR) {
        if (WSAGetLastError() != WSAEWOULDBLOCK) Disconnect();
        return;
    }
    m_recvLen += received;
    ProcessRecv();
}

void NetworkClient::ProcessRecv()
{
    while (m_recvLen >= (int)sizeof(PacketHeader)) {
        auto* header = reinterpret_cast<PacketHeader*>(m_recvBuf);
        if (m_recvLen < header->size) break;

        if (m_callback)
            m_callback(header, header->size);

        int remaining = m_recvLen - header->size;
        memmove(m_recvBuf, m_recvBuf + header->size, remaining);
        m_recvLen = remaining;
    }
}

bool NetworkClient::Send(const void* data, int size)
{
    if (!m_connected) return false;
    return send(m_sock, (const char*)data, size, 0) == size;
}

// V1: ceoName 추가
void NetworkClient::SendJoin(const char* companyName, const char* ceoName)
{
    PKT_C2S_Join pkt{};
    InitPacket(pkt, PacketType::C2S_JOIN);
    strncpy_s(pkt.companyName, companyName, 31);
    strncpy_s(pkt.ceoName, ceoName, 31);
    Send(&pkt, sizeof(pkt));
}

void NetworkClient::SendReady()
{
    PKT_C2S_Ready pkt{};
    InitPacket(pkt, PacketType::C2S_READY);
    Send(&pkt, sizeof(pkt));
}

// V1: 위험보험료 12개 + 사업비구조로 변경
void NetworkClient::SendInput(int round,
    double netPremium[2][6],
    double expenseRatio,
    double commissionRatio,
    double advertisingRatio,
    double stockRatio)
{
    PKT_C2S_SubmitInput pkt{};
    InitPacket(pkt, PacketType::C2S_SUBMIT_INPUT);
    pkt.roundNumber = round;
    pkt.expenseRatio = expenseRatio;
    pkt.commissionRatio = commissionRatio;
    pkt.advertisingRatio = advertisingRatio;
    pkt.stockRatio = stockRatio;
    for (int g = 0; g < 2; g++)
        for (int a = 0; a < 6; a++)
            pkt.netPremium[g][a] = netPremium[g][a];
    Send(&pkt, sizeof(pkt));
}