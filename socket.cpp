#include <bits/stdc++.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>
#include <iostream>
#include <random>
#include <random>
#include <chrono>
#include <sys/time.h>
#include <errno.h>
#include <string>
#include <fstream>
#include <fcntl.h>

#include "socket.hpp"

const int MAX_WAIT_UNTIL_RETRY_HANDSHAKE = 12; // Timeout for when client is wating segments.
                                               // If client waits longer than this, it assumes the server went wrong and retries handshake.

const int HANDSHAKE_TIMEOUT_SEC_CLIENT = 2; // Timeout for client (seconds)
const int HANDSHAKE_TIMEOUT_SEC_SERVER = 4; // Timeout for server (seconds)
const int MAX_RETRIES = 10;                 // Maximum number of retries

TCPSocket::TCPSocket() : port(0), segmentHandler(nullptr), status(LISTEN)
{
    socket = ::socket(AF_INET, SOCK_DGRAM, 0);
    this->segmentHandler = new SegmentHandler();
}

void setSocketTimeout(int sockfd, int seconds)
{
    struct timeval tv;
    tv.tv_sec = seconds;
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
    {
        throw std::runtime_error("Failed to set socket timeout");
    }
}
pair<struct sockaddr_in, int> TCPSocket::listen()
{
    if (socket < 0)
    {
        throw std::runtime_error("Socket creation failed");
    }

    setSocketTimeout(socket, HANDSHAKE_TIMEOUT_SEC_SERVER);

    struct sockaddr_in serverAddr;
    std::memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(socket, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
    {
        ::close(socket);
        throw std::runtime_error("Failed to bind socket. Try a different port.");
    }

    int clientPort = -1;
    status = LISTEN;
    std::cout << "[i] Listening to the broadcast port for clients." << std::endl;

    struct sockaddr_in clientAddr;
    socklen_t addrLen = sizeof(clientAddr);
    bool handshakeComplete = false;
    int handshakeRetries = 0;

    while (!handshakeComplete && handshakeRetries < MAX_RETRIES)
    {
        try
        {
            // Wait for SYN
            // int flags = fcntl(socket, F_GETFL, 0);
            // fcntl(socket, F_SETFL, flags | O_NONBLOCK);

            Segment synSegment;
            ssize_t received = recvfrom(socket, &synSegment, sizeof(Segment), 0,
                                        (struct sockaddr *)&clientAddr, &addrLen);

            if (received < 0)
            {
                throw std::runtime_error("Failed to receive SYN");
            }

            if (!synSegment.flags.SYN || !isValidChecksum(&synSegment))
            {
                throw std::runtime_error("Invalid SYN segment");
            }

            clientPort = synSegment.srcPort;

            std::cout << "[i] [Handshake] [S=" << synSegment.seqNum << "] Received SYN request from localhost:"
                      << clientPort << std::endl;

            // Generate and send SYN-ACK
            uint32_t serverSeq = generateSeqNum();
            Segment synAckSegment = synAck(serverSeq, synSegment.seqNum + 1);
            synAckSegment.srcPort = port;
            synAckSegment.dstPort = clientPort;
            updateChecksum(&synAckSegment);

            if (sendto(socket, &synAckSegment, sizeof(Segment), 0,
                       (struct sockaddr *)&clientAddr, sizeof(clientAddr)) < 0)
            {
                throw std::runtime_error("Failed to send SYN-ACK");
            }

            std::cout << "[i] [Handshake] [S=" << serverSeq << "] [A=" << synSegment.seqNum + 1
                      << "] Sending SYN-ACK request to localhost:" << clientPort << std::endl;

            status = SYN_RECEIVED;
            this->segmentHandler->setCurrentSeqnum(synSegment.seqNum + 1);

            // Wait for ACK
            Segment ackSegment;
            received = recvfrom(socket, &ackSegment, sizeof(Segment), 0,
                                (struct sockaddr *)&clientAddr, &addrLen);

            if (received < 0)
            {
                throw std::runtime_error("Failed to receive ACK");
            }

            if (!ackSegment.flags.ACK || !isValidChecksum(&ackSegment))
            {
                throw std::runtime_error("Invalid ACK segment");
            }

            std::cout << "[+] [Handshake] [A=" << ackSegment.ackNum
                      << "] Received ACK request from localhost:" << clientPort << std::endl;

            handshakeComplete = true;
            status = ESTABLISHED;
            std::cout << "[i] Sending input to localhost:" << clientPort << std::endl;
        }
        catch (const std::runtime_error &e)
        {
            handshakeRetries++;
            std::cout << "[X] [Error] Handshake attempt " << handshakeRetries << " failed: " << e.what() << std::endl;

            if (handshakeRetries < MAX_RETRIES)
            {
                std::cout << "[i] [Handshake] Retrying handshake..." << std::endl;
                sleep(1);
            }
            else
            {
                status = LISTEN;
                throw std::runtime_error("[X] Handshake failed after maximum retries");
            }
        }
    }

    if (handshakeComplete)
    {
        /// Return the connected client port
        assert(clientPort >= 0 and clientPort <= 65535);
        return make_pair(clientAddr, clientPort);
    }
    else
    {
        throw std::runtime_error("[X] Handshake failed after maximum retries");
    }
}

void TCPSocket::init_client(int32_t destPort)
{

    if (socket < 0)
    {
        throw std::runtime_error("Socket not initialized");
    }

    // Enable broadcast capability
    int broadcastEnable = 1;
    if (setsockopt(socket, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable)) < 0)
    {
        throw std::runtime_error("Failed to enable broadcast");
    }

    struct sockaddr_in destAddr;
    std::memset(&destAddr, 0, sizeof(destAddr));
    destAddr.sin_family = AF_INET;
    destAddr.sin_port = htons(destPort);

    string destIP = "255.255.255.255";
    if (destIP == "255.255.255.255")
    {

        destAddr.sin_addr.s_addr = INADDR_BROADCAST;
        std::cout << "[i] Starting broadcast seeking for active senders on port " << destPort << std::endl;
    }
    else if (inet_pton(AF_INET, destIP.c_str(), &destAddr.sin_addr) <= 0)
    {
        throw std::runtime_error("Invalid destination address");
    }

    bool handshakeComplete = false;
    int handshakeRetries = 0;

    while (!handshakeComplete && handshakeRetries < MAX_RETRIES)
    {
        try
        {
            // Send SYN
            status = SYN_SENT;

            uint32_t clientSeq = generateSeqNum();
            this->segmentHandler->setCurrentSeqnum(clientSeq + 1);
            Segment synSegment = syn(clientSeq);
            synSegment.srcPort = port;
            synSegment.dstPort = destPort;
            updateChecksum(&synSegment);

            if (sendto(socket, &synSegment, sizeof(Segment), 0,
                       (struct sockaddr *)&destAddr, sizeof(destAddr)) < 0)
            {
                throw std::runtime_error("Failed to send SYN");
            }

            std::cout << "[i] [Handshake] [S=" << clientSeq << "] Sending SYN request to "
                      << destIP << ":" << destPort << std::endl;
            this->ip = destIP;

            // Wait for SYN-ACK
            int flags = fcntl(socket, F_GETFL, 0);
            fcntl(socket, F_SETFL, flags | O_NONBLOCK);

            Segment synAckSegment;
            socklen_t addrLen = sizeof(destAddr);
            ssize_t received = recvfrom(socket, &synAckSegment, sizeof(Segment), 0,
                                        (struct sockaddr *)&destAddr, &addrLen);

            auto start = std::chrono::steady_clock::now();
            bool timedOut = false;

            while (received < 0)
            {
                auto now = std::chrono::steady_clock::now();
                if (std::chrono::duration_cast<std::chrono::seconds>(now - start).count() >= HANDSHAKE_TIMEOUT_SEC_CLIENT)
                {
                    timedOut = true;
                    break;
                }
                received = recvfrom(socket, &synAckSegment, sizeof(Segment), 0,
                                    (struct sockaddr *)&destAddr, &addrLen);
            }

            if (timedOut)
            {
                throw std::runtime_error("Timeout: Restarting handshake");
            }

            if (received < 0)
            {
                throw std::runtime_error("Failed to receive SYN-ACK");
            }

            if (!synAckSegment.flags.SYN || !synAckSegment.flags.ACK || !isValidChecksum(&synAckSegment))
            {
                throw std::runtime_error("Invalid SYN-ACK segment");
            }

            char senderIP[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &(destAddr.sin_addr), senderIP, INET_ADDRSTRLEN);
            std::cout << "[+] Found active sender at " << senderIP << ":"
                      << ntohs(destAddr.sin_port) << std::endl;
            destIP = senderIP;

            std::cout << "[+] [Handshake] [S=" << synAckSegment.seqNum << "] [A="
                      << synAckSegment.ackNum << "] Received SYN-ACK request from "
                      << destIP << ":" << destPort << std::endl;
            this->ip = destIP;

            // Send ACK
            Segment ackSegment = ack(synAckSegment.seqNum + 1);
            ackSegment.srcPort = port;
            ackSegment.dstPort = destPort;
            ackSegment.resrv = 1;
            updateChecksum(&ackSegment);

            if (sendto(socket, &ackSegment, sizeof(Segment), 0,
                       (struct sockaddr *)&destAddr, sizeof(destAddr)) < 0)
            {
                throw std::runtime_error("Failed to send ACK");
            }

            std::cout << "[i] [Handshake] [A=" << ackSegment.ackNum
                      << "] Sending ACK request to " << destIP << ":" << destPort << std::endl;

            handshakeComplete = true;
            status = ESTABLISHED;
            std::cout << "[i] [Established] Ready to receive input from " << destIP << ":" << destPort << std::endl;
        }
        catch (const std::runtime_error &e)
        {
            handshakeRetries++;
            std::cout << "[X] [ERROR] Handshake attempt " << handshakeRetries << " failed: " << e.what() << std::endl;

            if (handshakeRetries < MAX_RETRIES)
            {
                std::cout << "[i] [Handshake] Retrying handshake..." << std::endl;
                sleep(1);
            }
            else
            {
                status = LISTEN;
                throw std::runtime_error("Handshake failed after maximum retries");
            }
        }
    }
}

void TCPSocket::send(struct sockaddr_in clientAddr, int32_t port, void *dataStream, uint32_t dataSize)
{
    int ackcnt = 0;
    if (status != ESTABLISHED)
    {
        throw runtime_error("Connection not established");
    }

    // Initialize the segment handler with data
    segmentHandler->setDataStream((char *)dataStream, dataSize, this->port, port);

    // Sliding window variables
    const uint32_t SWS = segmentHandler->getWindowSize(); // Sending Window Size
    uint32_t LAR = this->segmentHandler->currentSeqNum;   // Last ACK Received
    uint32_t LFS = LAR;                                   // Last Frame Sent
    uint32_t initial_seqnum = LAR;

    auto seg_to_str = [initial_seqnum](unsigned SqNum)
    {
        unsigned segmentIdx = 1 + (SqNum - initial_seqnum) / 1460;

        std::ostringstream oss;
        oss.imbue(std::locale(""));
        oss << std::fixed << SqNum;
        auto formattedSqNum = oss.str();

        return "[S-" + to_string(segmentIdx) + " (sq=" + formattedSqNum + ")]";
    };

    // Timer for retransmission
    struct timeval timeout;
    timeout.tv_sec = 1; // 1 second timeout
    timeout.tv_usec = 0;

    map<uint32_t, bool> acked;
    map<uint32_t, chrono::steady_clock::time_point> timers;

    while (true)
    {
        // Check if we can send more segments
        while ((LFS - LAR) / 1460 < SWS)
        {
            Segment *nextSegment = segmentHandler->advanceWindow(13522022);
            if (nextSegment == nullptr)
                break; // No more data to send

            sendto(socket, nextSegment, sizeof(Segment), 0,
                   (sockaddr *)&clientAddr, sizeof(clientAddr));

            // Start timer for this segment
            timers[LFS] = chrono::steady_clock::now();
            acked[LFS] = false;

            if (nextSegment->flags.FIN)
            {
                cout << "[i] [Established] Sending final segment with FIN flag: " << seg_to_str(nextSegment->seqNum) << "\n";
            }
            else
            {
                cout << "[i] [Established] " << seg_to_str(nextSegment->seqNum) << " sent" << endl;
            }
            LFS += 1460;

            if ((LFS - LAR) / 1460 >= SWS)
                cout << "[i] [Established] Sliding window now full. Waiting for ACKs...\n";
        }

        int flags = fcntl(socket, F_GETFL, 0);
        fcntl(socket, F_SETFL, flags | O_NONBLOCK);

        while (1)
        {
            // cout << "Ayam2\n";
            // Receive ACK
            Segment ackSegment;
            sockaddr_in src;
            socklen_t srcLen = sizeof(src);

            int bytesRead = recvfrom(socket, &ackSegment, sizeof(Segment), 0,
                                     (struct sockaddr *)&src, &srcLen);
            int ackExist = bytesRead > 0;

            if (!ackExist)
                break;

            if (isValidChecksum(&ackSegment) && ackSegment.flags.ACK)
            {
                uint32_t ackNum = ackSegment.ackNum;
                // Mark as acknowledged
                cout << "[+] [Established] ACK received for: " << seg_to_str(ackNum) << endl;
                acked[(ackNum - 1)] = true;
            }
        }
        while (acked[LAR])
            LAR += 1460, ackcnt++;

        // Check for timeouts
        auto now = chrono::steady_clock::now();
        for (uint32_t i = LAR; i < LFS; i += 1460)
        {
            if (!acked[i])
            {

                auto elapsed = chrono::duration_cast<chrono::milliseconds>(now - timers[i]).count();

                if (elapsed > 3000)
                { // 1 second timeout

                    // Retransmit
                    cout << "[i] [Established] TIMEOUT: Retransmitting segment " << seg_to_str(i) << endl;
                    int idx = (i - initial_seqnum) / 1460;
                    assert(idx >= 0 && idx < segmentHandler->segCount);
                    Segment *retransSegment = &segmentHandler->segmentBuffer[(i - initial_seqnum) / 1460];
                    sendto(socket, retransSegment, sizeof(Segment), 0,
                           (struct sockaddr *)&clientAddr, sizeof(clientAddr));

                    timers[i] = now;
                }
            }
        }

        // Check if all data has been sent and acknowledged
        if (ackcnt >= segmentHandler->segCount && LAR >= LFS - 1460)
        {
            cout << "[i] [Closing] All segments have been ACKed.\n";
            assert(ackcnt == segmentHandler->segCount);
            break;
        }
    }
}

int32_t TCPSocket::recv(void *buffer, uint32_t length, int destPort)
{

start_recv:
    sleep(1);

    if (status != ESTABLISHED)
    {
        throw runtime_error("Connection not established");
    }

    // Sliding window variables

    const uint32_t RWS = segmentHandler->getWindowSize(); // Receive Window Size
    uint32_t initial_seqnum = this->segmentHandler->currentSeqNum;
    uint32_t LFR = this->segmentHandler->currentSeqNum;                    // Last Frame Received
    uint32_t LAF = this->segmentHandler->currentSeqNum + (RWS - 1) * 1460; // Largest Acceptable Frame

    auto seg_to_str = [initial_seqnum](unsigned SqNum)
    {
        unsigned segmentIdx = 1 + (SqNum - initial_seqnum) / 1460;

        std::ostringstream oss;
        oss.imbue(std::locale(""));
        oss << std::fixed << SqNum;
        auto formattedSqNum = oss.str();

        return "[S-" + to_string(segmentIdx) + " (sq=" + formattedSqNum + ")]";
    };

    map<uint32_t, int> received;
    map<uint32_t, Segment> receivedSegments;
    uint32_t bytesReceived = 0;
    int initAcked = 1, try_attempts = 0;
    int HAS_STARTED_SENDING_DATA = 0;

    int wait_count = 0;
    int flags = fcntl(socket, F_GETFL, 0);
    fcntl(socket, F_SETFL, flags | O_NONBLOCK);

    while (bytesReceived < length && !receivedSegments[LFR - 1460].flags.FIN)
    {
        // Receive segment
        Segment segment;
        sockaddr_in src;
        socklen_t srcLen = sizeof(src);

        int recvBytes = recvfrom(socket, &segment, sizeof(Segment), 0,
                                 (struct sockaddr *)&src, &srcLen);

        if (recvBytes < 0)
        {
            if (HAS_STARTED_SENDING_DATA)
            {
                wait_count++; /* Even further guarding against failed last ACK.*/
                if (wait_count == MAX_WAIT_UNTIL_RETRY_HANDSHAKE)
                {
                    cout << "[X] [ERROR] Waited too long for segments.\n";
                    cout << "[X] [ERROR] Assuming handshake failed.\n";
                    cout << "[i] [Handshake] Retrying handshake...\n";
                    sleep(1);
                    init_client(destPort);
                    goto start_recv;
                }

                cout << "[~] [Established] Waiting for segments to be sent..." << '(' << wait_count << "s)\n";
                sleep(1);
                continue;
            }
            else
            {
                cout << "[X] [ERROR] Waited too long for segments.\n";
                cout << "[X] [ERROR] Assuming handshake failed.\n";
                cout << "[i] [Handshake] Retrying handshake...\n";
                sleep(1);
                init_client(destPort);
                goto start_recv;
            }
        }

        HAS_STARTED_SENDING_DATA = 1;
        if (!isValidChecksum(&segment))
        {
            cout << "[X] [ERROR] Checksum failed for segment " << seg_to_str(segment.seqNum) << endl;
            continue;
        }

        uint32_t seqNum = segment.seqNum;

        // Store segment
        if (!received[seqNum])
        {
            received[seqNum] = true;
            receivedSegments.emplace(seqNum, segment);
            cout << "[+] [Established] Segment " << seg_to_str(seqNum) << " accepted" << endl;
        }
        else
        {
            Segment ackSegment = ack(seqNum + 1);
            int err = sendto(socket, &ackSegment, sizeof(Segment), 0,
                             (struct sockaddr *)&src, srcLen);

            cout << "[i] [Established] Already received segment " << seg_to_str(seqNum) << " ACK Resent.\n";
        }

        // Check if segment is outside window
        if (seqNum > LAF || seqNum < LFR)
        {
            cout << "[X] [ERROR] Segment " << seg_to_str(seqNum) << " outside window\n";
            cout << "    Current window: " << seg_to_str(LFR) << " <-----> " << seg_to_str(LAF) << endl;
            continue;
        }

        /**
         * If it gets to this point, it means the connection is beyond established.
         * This variable should be set to 0 to prevent going back to handshake.
         */
        wait_count = 0;

        // Check for consecutive segments
        while (received[LFR])
        {
            // Copy data to buffer
            memcpy((uint8_t *)buffer + bytesReceived,
                   receivedSegments[LFR].payload,
                   sizeof(segment.payload));

            bytesReceived += sizeof(segment.payload);

            // Send cumulative ACK
            Segment ackSegment = ack(LFR + 1);
            int err = sendto(socket, &ackSegment, sizeof(Segment), 0,
                             (struct sockaddr *)&src, srcLen);

            if (err != -1)
                cout << "[i] [Established] " << seg_to_str(LFR + 1) << " ACK Sent.\n";
            else
                cout << "[X] [ERROR] " << seg_to_str(LFR + 1) << "ACK not sent.\n";

            LFR += 1460;
            LAF = LFR + (RWS - 1) * 1460;
        }
    }

    return bytesReceived;
}

void TCPSocket::close_client()
{

    cout << "[i] [Closing] FIN segment received.\n";
    cout << "[i] [Closing] ACKing all segments until final ACK is received.\n";

    sockaddr_in src;
    socklen_t srcLen;
    ssize_t received;
    Segment segment;
    auto start = std::chrono::steady_clock::now();
    bool timedOut = false;
    do
    {
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - start).count() >= 10)
        {
            timedOut = true;
            break;
        }

        received = recvfrom(socket, &segment, sizeof(Segment), 0,
                            (struct sockaddr *)&src, &srcLen);

        if (received <= 0)
            continue;

        if (!isValidChecksum(&segment))
        {
            cout << "[X] [Error] Received segment with faulty checksum. Ignoring.\n";
            continue;
        }

        if (!segment.flags.ACK)
        {
            Segment ackSegment = ack(segment.seqNum + 1);
            sendto(socket, &ackSegment, sizeof(Segment), 0,
                   (struct sockaddr *)&src, srcLen);
            start = std::chrono::steady_clock::now();

            cout << "[+] [Closing] Received non-ACK segment with sequence number " << segment.seqNum << '\n';
            cout << "    ACK has been resent for this segment\n";
        }
        else
            break;

    } while (true);

    if (timedOut)
    {
        cout << "[-] [Closing] Waited too long for final ACK.\n";
        cout << "[-] [Closing] Assuming server has closed successfully.\n";
    }
    else
    {
        cout << "[+] [Closing] Final ACK received.\n";
    }

    cout << "[i] [Closing] Closing sockets.\n";

    if (socket >= 0)
    {
        ::close(socket);
        socket = -1;
    }

    if (segmentHandler)
    {
        delete segmentHandler;
        segmentHandler = nullptr;
    }

    cout << "[i] [Closing] Connection closed successfully.\n";
}

void TCPSocket::close_server(sockaddr_in clientAddr)
{
    // Send 5 times ack
    for (int i = 0; i < 5; i++)
    {
        socklen_t srcLen = sizeof(clientAddr);
        Segment ackSeg = ack(this->segmentHandler->currentSeqNum);
        if (
            sendto(socket, &ackSeg, sizeof(Segment), 0, (struct sockaddr *)&clientAddr, srcLen) < 0)
            cout << "[X] [Error] Final ACK unsent.\n";
        else
            cout << "[i] [Closing] Final ACK sent to client.\n";
    }

    cout << "[i] [Closing] Closing sockets.\n";
    if (socket >= 0)
    {
        ::close(socket);
        socket = -1;
    }

    if (segmentHandler)
    {
        delete segmentHandler;
        segmentHandler = nullptr;
    }

    cout << "[i] [Closing] Connection closed successfully.\n";
}

uint32_t TCPSocket::generateSeqNum()
{
    uint32_t random_num;
    std::ifstream urandom("/dev/urandom", std::ios::binary);

    if (!urandom)
    {
        throw std::runtime_error("Failed to open /dev/urandom");
    }

    urandom.read(reinterpret_cast<char *>(&random_num), sizeof(random_num));

    if (urandom.fail())
    {
        urandom.close();
        throw std::runtime_error("Failed to read from /dev/urandom");
    }

    urandom.close();
    return random_num;
}