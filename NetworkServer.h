#pragma once
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>
#include "../InsuranceLib/Packet.h"

#pragma comment(lib, "ws2_32.lib")

// ============================================================
//  TCP 서버 (WinSock2)
//  클라이언트 접속 수락, 패킷 수신/송신 담당
// ============================================================

struct ClientSession
{
    SOCKET  sock;
    int     playerId;
    char* recvBuf;
    int     recvLen;
    bool    connected;
};

// 패킷 수신 콜백 타입
using PacketCallback = std::function<void(int playerId, const PacketHeader*, int size)>;

class NetworkServer
{
public:
    NetworkServer();
    ~NetworkServer();

    bool Start(int port);
    void Stop();
    void Update();  // 메인 루프에서 매 프레임 호출

    // 특정 클라이언트에게 전송
    bool Send(int playerId, const void* data, int size);

    // 모든 클라이언트에게 브로드캐스트
    void Broadcast(const void* data, int size);

    // 수신 콜백 등록
    void SetPacketCallback(PacketCallback cb) { m_callback = cb; }

    int  GetClientCount() const;
    bool IsRunning()      const { return m_running; }

private:
    SOCKET              m_listenSock;
    std::vector<ClientSession> m_clients;
    std::mutex          m_mutex;
    std::atomic<bool>   m_running;
    PacketCallback      m_callback;
    int                 m_nextPlayerId;

    void AcceptNew();
    void RecvAll();
    void DisconnectClient(ClientSession& client);
};
