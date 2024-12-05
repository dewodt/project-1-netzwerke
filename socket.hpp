#ifndef socket_h
#define socket_h

#include <sys/socket.h>
#include <string>
#include <functional>
#include "segment.hpp"
#include "segment_handler.hpp"

using namespace std;

// for references
// https://maxnilz.com/docs/004-network/003-tcp-connection-state/
// You can use a different state enum if you'd like
enum TCPStatusEnum
{
    LISTEN = 0,
    SYN_SENT = 1,
    SYN_RECEIVED = 2,
    ESTABLISHED = 3,
    FIN_WAIT_1 = 4,
    FIN_WAIT_2 = 5,
    CLOSE_WAIT = 6,
    CLOSING = 7,
    LAST_ACK = 8
};

class TCPSocket
{
    // todo add tcp connection state?
private:
    /**
     * The ip address and port for the socket instance
     * Not to be confused with ip address and port of the connected connection
     */
    string ip;
    int32_t port;

    /**
     * Socket descriptor
     */
    int32_t socket;

    SegmentHandler *segmentHandler;

    TCPStatusEnum status;

public:
    void setPort(int p)
    {
        this->port = p;
    }
    TCPSocket();
    uint32_t generateSeqNum();
    
    /**
     * @return socket address of client and integer port of connected client
     */
    pair<struct sockaddr_in, int> listen();
    void init_client(string ip, int32_t port, void *dataStream, uint32_t dataSize);



    void send(string ip, int32_t port, void *dataStream, uint32_t dataSize);
    void sendTemp(struct sockaddr_in clientAddr, int32_t port, void *dataStream, uint32_t dataSize);


    int32_t recv(void *buffer, uint32_t length);
    int32_t recvTemp(void *buffer, uint32_t length);
    void close();
};

#endif