#include "NetworkServer.h"
#include <cstdio>

NetworkServer::NetworkServer()
    : m_listenSock(INVALID_SOCKET)
    , m_running(false)
    , m_nextPlayerId(1)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
}

NetworkServer::~NetworkServer()
{
    Stop();
    WSACleanup();
}

bool NetworkServer::Start(int port)
{
    m_listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_listenSock == INVALID_SOCKET) return false;

    // 소켓 논블로킹 설정
    u_long mode = 1;
    ioctlsocket(m_listenSock, FIONBIO, &mode);

    // SO_REUSEADDR
    int opt = 1;
    setsockopt(m_listenSock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(static_cast<u_short>(port));
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(m_listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(m_listenSock);
        return false;
    }
    if (listen(m_listenSock, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(m_listenSock);
        return false;
    }

    m_running = true;
    printf("[Server] Listening on port %d\n", port);
    return true;
}

void NetworkServer::Stop()
{
    m_running = false;
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& c : m_clients)
        if (c.sock != INVALID_SOCKET) closesocket(c.sock);
    m_clients.clear();
    if (m_listenSock != INVALID_SOCKET) {
        closesocket(m_listenSock);
        m_listenSock = INVALID_SOCKET;
    }
}

void NetworkServer::Update()
{
    if (!m_running) return;
    AcceptNew();
    RecvAll();
}

void NetworkServer::AcceptNew()
{
    sockaddr_in clientAddr{};
    int addrLen = sizeof(clientAddr);
    SOCKET newSock = accept(m_listenSock, (sockaddr*)&clientAddr, &addrLen);
    if (newSock == INVALID_SOCKET) return;

    if (GetClientCount() >= GameConst::MAX_PLAYERS) {
        closesocket(newSock);
        return;
    }

    u_long mode = 1;
    ioctlsocket(newSock, FIONBIO, &mode);

    int newId = 0;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        ClientSession session{};
        session.sock = newSock;
        session.playerId = m_nextPlayerId++;
        session.recvLen = 0;
        session.connected = true;
        session.recvBuf = new char[GameConst::RECV_BUFFER_SIZE];  // 힙에 할당
        newId = session.playerId;
        m_clients.push_back(session);
    }

    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &clientAddr.sin_addr, ip, INET_ADDRSTRLEN);
    printf("[Server] 클라이언트 접속: ID=%d IP=%s\n", newId, ip);
}

void NetworkServer::RecvAll()
{
    std::vector<std::pair<int, std::vector<char>>> packets; // playerId, 패킷 데이터

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (auto& client : m_clients) {
            if (!client.connected) continue;

            int avail = GameConst::RECV_BUFFER_SIZE - client.recvLen;
            int received = recv(client.sock,
                client.recvBuf + client.recvLen, avail, 0);
            if (received == 0) { DisconnectClient(client); continue; }
            if (received == SOCKET_ERROR) {
                if (WSAGetLastError() != WSAEWOULDBLOCK)
                    DisconnectClient(client);
                continue;
            }
            client.recvLen += received;

            // 완성된 패킷만 추출해서 저장, 콜백은 락 밖에서 호출
            while (client.recvLen >= (int)sizeof(PacketHeader)) {
                auto* header = reinterpret_cast<PacketHeader*>(client.recvBuf);
                if (client.recvLen < header->size) break;

                std::vector<char> pkt(client.recvBuf, client.recvBuf + header->size);
                packets.push_back({ client.playerId, pkt });

                int remaining = client.recvLen - header->size;
                memmove(client.recvBuf, client.recvBuf + header->size, remaining);
                client.recvLen = remaining;
            }
        }

        m_clients.erase(
            std::remove_if(m_clients.begin(), m_clients.end(),
                [](const ClientSession& c) { return !c.connected; }),
            m_clients.end());
    }

    // 락 밖에서 콜백 호출
    for (auto& [playerId, data] : packets) {
        if (m_callback) {
            auto* header = reinterpret_cast<PacketHeader*>(data.data());
            m_callback(playerId, header, (int)data.size());
        }
    }
}


bool NetworkServer::Send(int playerId, const void* data, int size)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& c : m_clients) {
        if (c.playerId == playerId && c.connected) {
            int sent = send(c.sock, (const char*)data, size, 0);
            return (sent == size);
        }
    }
    return false;
}

void NetworkServer::Broadcast(const void* data, int size)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto& c : m_clients) {
        if (c.connected)
            send(c.sock, (const char*)data, size, 0);
    }
}

int NetworkServer::GetClientCount() const
{
    return static_cast<int>(m_clients.size());
}

void NetworkServer::DisconnectClient(ClientSession& client)
{
    printf("[Server] 클라이언트 연결 끊김: ID=%d\n", client.playerId);
    closesocket(client.sock);
    client.sock = INVALID_SOCKET;
    client.connected = false;
    delete[] client.recvBuf;   // 추가
    client.recvBuf = nullptr;  // 추가
}
