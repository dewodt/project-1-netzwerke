#include "socket.hpp"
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

const int HANDSHAKE_TIMEOUT_SEC = 2000000; // Timeout (seconds)
const int MAX_RETRIES = 10;                // Maximum number of retries

TCPSocket::TCPSocket() : port(0), segmentHandler(nullptr), status(LISTEN)
{
    socket = ::socket(AF_INET, SOCK_DGRAM, 0);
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

void TCPSocket::listen() {
    if (socket < 0) {
        throw std::runtime_error("Socket creation failed");
    }
    
    setSocketTimeout(socket, HANDSHAKE_TIMEOUT_SEC);

    struct sockaddr_in serverAddr;
    std::memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(socket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        ::close(socket);
        throw std::runtime_error("Failed to bind socket");
    }

    status = LISTEN;
    std::cout << "[i] Listening to the broadcast port for clients." << std::endl;

    // Wait for SYN
    struct sockaddr_in clientAddr;
    socklen_t addrLen = sizeof(clientAddr);
    Segment synSegment;
    
    ssize_t received = recvfrom(socket, &synSegment, sizeof(Segment), 0,
                               (struct sockaddr*)&clientAddr, &addrLen);
                               
    if (received < 0 || !synSegment.flags.SYN) {
        throw std::runtime_error("Failed to receive valid SYN");
    }

    int clientPort = synSegment.srcPort; 

    std::cout << "[i] [Handshake] [S=" << synSegment.seqNum << "] Received SYN request from localhost:" 
              << clientPort << std::endl;

    // Generate and send SYN-ACK
    uint32_t serverSeq = generateSeqNum();
    Segment synAckSegment = synAck(serverSeq, synSegment.seqNum + 1);
    synAckSegment.srcPort = port; 
    synAckSegment.dstPort = clientPort;
    
    if (sendto(socket, &synAckSegment, sizeof(Segment), 0,
               (struct sockaddr*)&clientAddr, sizeof(clientAddr)) < 0) {
        throw std::runtime_error("Failed to send SYN-ACK");
    }

    std::cout << "[i] [Handshake] [S=" << serverSeq << "] [A=" << synSegment.seqNum + 1 
              << "] Sending SYN-ACK request to localhost:" << clientPort << std::endl;

    status = SYN_RECEIVED;
    
    // Wait for ACK
    Segment ackSegment;
    received = recvfrom(socket, &ackSegment, sizeof(Segment), 0,
                       (struct sockaddr*)&clientAddr, &addrLen);
                       
    if (received < 0 || !ackSegment.flags.ACK) {
        throw std::runtime_error("Failed to receive valid ACK");
    }

    std::cout << "[+] [Handshake] [A=" << ackSegment.ackNum 
              << "] Received ACK request from localhost:" << clientPort << std::endl;

    status = ESTABLISHED;
    std::cout << "[i] Sending input to localhost:" << clientPort << std::endl;
}

void TCPSocket::send(string destIP, int32_t destPort, void* dataStream, uint32_t dataSize) {
    if (socket < 0) {
        throw std::runtime_error("Socket not initialized");
    }
    
    struct sockaddr_in destAddr;
    std::memset(&destAddr, 0, sizeof(destAddr));
    destAddr.sin_family = AF_INET;
    destAddr.sin_port = htons(destPort);

    if (inet_pton(AF_INET, destIP.c_str(), &destAddr.sin_addr) <= 0)
    {
        throw std::runtime_error("Invalid destination address");
    }

    // Send SYN
    status = SYN_SENT;
    uint32_t clientSeq = generateSeqNum();
    Segment synSegment = syn(clientSeq);
    synSegment.srcPort = port;
    synSegment.dstPort = destPort; 
    
    std::cout << "[i] [Handshake] [S=" << clientSeq << "] Sending SYN request to " 
              << destIP << ":" << destPort << std::endl;

    if (sendto(socket, &synSegment, sizeof(Segment), 0,
               (struct sockaddr*)&destAddr, sizeof(destAddr)) < 0) {
        throw std::runtime_error("Failed to send SYN");
    }

    // Wait for SYN-ACK
    Segment synAckSegment;
    socklen_t addrLen = sizeof(destAddr);
    ssize_t received = recvfrom(socket, &synAckSegment, sizeof(Segment), 0,
                               (struct sockaddr*)&destAddr, &addrLen);
                               
    if (received < 0 || !synAckSegment.flags.SYN || !synAckSegment.flags.ACK) {
        throw std::runtime_error("Failed to receive valid SYN-ACK");
    }

    std::cout << "[+] [Handshake] [S=" << synAckSegment.seqNum << "] [A=" 
              << synAckSegment.ackNum << "] Received SYN-ACK request from " 
              << destIP << ":" << destPort << std::endl;

    // Send ACK
    Segment ackSegment = ack(synAckSegment.seqNum + 1);
    ackSegment.srcPort = port; 
    ackSegment.dstPort = destPort; 
    
    if (sendto(socket, &ackSegment, sizeof(Segment), 0,
               (struct sockaddr*)&destAddr, sizeof(destAddr)) < 0) {
        throw std::runtime_error("Failed to send ACK");
    }

    std::cout << "[i] [Handshake] [A=" << ackSegment.ackNum 
              << "] Sending ACK request to " << destIP << ":" << destPort << std::endl;

    status = ESTABLISHED;
    std::cout << "[i] Ready to receive input from " << destIP << ":" << destPort << std::endl;
    
    // WAIT FOR DATA
    // recv


    // if (handshakeComplete) {
    //     if (!segmentHandler) {
    //         segmentHandler = new SegmentHandler();
    //     }
    //      // TODO: Implement file transfer
    //     segmentHandler->setDataStream(static_cast<uint8_t*>(dataStream), dataSize);

    //     uint8_t windowSize = segmentHandler->getWindowSize();
    //     Segment* segments = segmentHandler->advanceWindow(windowSize);
    //     int segmentCount = 1;

    //     while (segments != nullptr) {
    //         for (uint8_t i = 0; i < windowSize; i++) {
    //             int sendRetries = 0;
    //             bool segmentAcked = false;

    //             while (sendRetries < MAX_RETRIES && !segmentAcked) {
    //                 try {
    //                     updateChecksum(&segments[i]);
                        
    //                     if (sendto(socket, &segments[i], sizeof(Segment), 0,
    //                               (struct sockaddr*)&destAddr, sizeof(destAddr)) < 0) {
    //                         throw std::runtime_error("Failed to send segment");
    //                     }
                        
    //                     std::cout << "[i] [Established] [Seg " << segmentCount << "] [S="
    //                               << segments[i].seqNum << "] Sent (Attempt " << sendRetries + 1 << ")" << std::endl;

    //                     Segment ackSegment;
    //                     socklen_t addrLen = sizeof(destAddr);
    //                     ssize_t received = recvfrom(socket, &ackSegment, sizeof(Segment), 0,
    //                                               (struct sockaddr*)&destAddr, &addrLen);
                        
    //                     if (received < 0) {
    //                         if (errno == EAGAIN || errno == EWOULDBLOCK) {
    //                             // TODO: Go back N timeout handler
    //                             throw std::runtime_error("Timeout waiting for ACK");
    //                         }
    //                         throw std::runtime_error("Failed to receive ACK");
    //                     }

    //                     if (ackSegment.flags.ACK) {
    //                         segmentAcked = true;
    //                         std::cout << "[i] [Established] [Seg " << segmentCount << "] [A="
    //                                   << ackSegment.ackNum << "] ACKed" << std::endl;
    //                     }
    //                 }
    //                 catch (const std::runtime_error& e) {
    //                     std::cout << "[!] Segment " << segmentCount << " attempt " << sendRetries + 1 
    //                               << " failed: " << e.what() << std::endl;
    //                     sendRetries++;
                        
    //                     if (sendRetries == MAX_RETRIES) {
    //                         throw std::runtime_error("Failed to send segment after maximum retries");
    //                     }
                        
    //                     sleep(1);
    //                 }
    //             }
    //             segmentCount++;
    //         }

    //         segments = segmentHandler->advanceWindow(windowSize);
    //     }

    //     try {
    //         Segment finSegment = fin();
    //         std::cout << "[i] [Closing] Sending FIN request to " << destIP << ":" << destPort << std::endl;
            
    //         if (sendto(socket, &finSegment, sizeof(Segment), 0,
    //                   (struct sockaddr*)&destAddr, sizeof(destAddr)) < 0) {
    //             throw std::runtime_error("Failed to send FIN");
    //         }

    //         status = FIN_WAIT_1;
            
    //         Segment finAckSegment;
    //         socklen_t addrLen = sizeof(destAddr);
    //         if (recvfrom(socket, &finAckSegment, sizeof(finAckSegment), 0,
    //                      (struct sockaddr*)&destAddr, &addrLen) > 0) {
    //             if (finAckSegment.flags.FIN && finAckSegment.flags.ACK) {
    //                 status = FIN_WAIT_2;
    //                 std::cout << "[+] [Closing] Received FIN-ACK request from "
    //                           << destIP << ":" << destPort << std::endl;
    //             }
    //         }
    //     }
    //     catch (const std::runtime_error& e) {
    //         std::cout << "[!] Connection termination failed: " << e.what() << std::endl;
    //     }

    //     std::cout << "[i] Connection closed successfully" << std::endl;
    // }

}

void TCPSocket::sendTemp(string ip, int32_t port, void *dataStream, uint32_t dataSize)
{
    if (status != ESTABLISHED)
    {
        throw runtime_error("Connection not established");
    }

    // Initialize the segment handler with data
    segmentHandler->setDataStream((uint8_t *)dataStream, dataSize);

    // Sliding window variables
    uint32_t LAR = 0;                                     // Last ACK Received
    uint32_t LFS = 0;                                     // Last Frame Sent
    const uint32_t SWS = segmentHandler->getWindowSize(); // Sending Window Size

    // Timer for retransmission
    struct timeval timeout;
    timeout.tv_sec = 1; // 1 second timeout
    timeout.tv_usec = 0;

    fd_set readfds;
    vector<chrono::steady_clock::time_point> timers(SWS);
    vector<bool> acked(SWS, false);

    while (true)
    {
        // Check if we can send more segments
        while (LFS - LAR < SWS)
        {
            Segment *nextSegment = segmentHandler->advanceWindow(1);
            if (nextSegment == nullptr)
                break; // No more data to send

            // Set sequence number and send
            nextSegment->seqNum = LFS;
            nextSegment->srcPort = this->port;
            nextSegment->dstPort = port;
            updateChecksum(nextSegment);

            // Send using UDP
            sockaddr_in dest;
            dest.sin_family = AF_INET;
            dest.sin_port = htons(port);
            inet_pton(AF_INET, ip.c_str(), &dest.sin_addr);
            sendto(socket, nextSegment, sizeof(Segment), 0,
                   (struct sockaddr *)&dest, sizeof(dest));

            // Start timer for this segment
            timers[LFS % SWS] = chrono::steady_clock::now();
            acked[LFS % SWS] = false;

            cout << "[Send] Segment " << LFS << " sent" << endl;
            LFS++;
        }

        // Check for ACKs and timeouts
        FD_ZERO(&readfds);
        FD_SET(socket, &readfds);

        int ready = select(socket + 1, &readfds, NULL, NULL, &timeout);

        if (ready > 0)
        {
            // Receive ACK
            Segment ackSegment;
            sockaddr_in src;
            socklen_t srcLen = sizeof(src);

            recvfrom(socket, &ackSegment, sizeof(Segment), 0,
                     (struct sockaddr *)&src, &srcLen);

            if (isValidChecksum(&ackSegment) && ackSegment.flags.ACK)
            {
                uint32_t ackNum = ackSegment.ackNum;

                // Mark as acknowledged
                if (ackNum > LAR && ackNum <= LFS)
                {
                    cout << "[Recv] ACK " << ackNum << " received" << endl;
                    LAR = ackNum;
                    acked[(ackNum - 1) % SWS] = true;
                }
            }
        }

        // Check for timeouts
        auto now = chrono::steady_clock::now();
        for (uint32_t i = LAR; i < LFS; i++)
        {
            if (!acked[i % SWS])
            {
                auto elapsed = chrono::duration_cast<chrono::milliseconds>(now - timers[i % SWS]).count();

                if (elapsed > 1000)
                { // 1 second timeout
                    // Retransmit
                    cout << "[Timeout] Retransmitting segment " << i << endl;
                    Segment *retransSegment = segmentHandler->advanceWindow(i - LAR);
                    retransSegment->seqNum = i;
                    updateChecksum(retransSegment);

                    sockaddr_in dest;
                    dest.sin_family = AF_INET;
                    dest.sin_port = htons(port);
                    inet_pton(AF_INET, ip.c_str(), &dest.sin_addr);
                    sendto(socket, retransSegment, sizeof(Segment), 0,
                           (struct sockaddr *)&dest, sizeof(dest));

                    timers[i % SWS] = now;
                }
            }
        }

        // Check if all data has been sent and acknowledged
        if (segmentHandler->advanceWindow(1) == nullptr && LAR == LFS)
        {
            break;
        }
    }
}

int32_t TCPSocket::recvTemp(void *buffer, uint32_t length)
{
    if (status != ESTABLISHED)
    {
        throw runtime_error("Connection not established");
    }

    // Sliding window variables
    uint32_t LFR = 0;                                     // Last Frame Received
    const uint32_t RWS = segmentHandler->getWindowSize(); // Receive Window Size
    uint32_t LAF = RWS;                                   // Largest Acceptable Frame

    vector<bool> received(RWS, false);
    vector<Segment> receivedSegments(RWS);
    uint32_t bytesReceived = 0;

    while (bytesReceived < length)
    {
        // Receive segment
        Segment segment;
        sockaddr_in src;
        socklen_t srcLen = sizeof(src);

        int recvBytes = recvfrom(socket, &segment, sizeof(Segment), 0,
                                 (struct sockaddr *)&src, &srcLen);

        if (recvBytes < 0)
            continue;

        if (!isValidChecksum(&segment))
        {
            cout << "[Error] Checksum failed for segment " << segment.seqNum << endl;
            continue;
        }

        uint32_t seqNum = segment.seqNum;

        // Check if segment is within window
        if (seqNum > LAF || seqNum <= LFR)
        {
            cout << "[Recv] Segment " << seqNum << " outside window" << endl;
            // Send ACK for last good segment
            Segment ackSegment = ack(LFR + 1);
            sendto(socket, &ackSegment, sizeof(Segment), 0,
                   (struct sockaddr *)&src, srcLen);
            continue;
        }

        // Store segment
        uint32_t index = seqNum % RWS;
        if (!received[index])
        {
            received[index] = true;
            receivedSegments[index] = segment;
            cout << "[Recv] Segment " << seqNum << " accepted" << endl;
        }

        // Check for consecutive segments
        while (received[LFR % RWS])
        {
            // Copy data to buffer
            memcpy((uint8_t *)buffer + bytesReceived,
                   receivedSegments[LFR % RWS].payload,
                   sizeof(segment.payload));

            bytesReceived += sizeof(segment.payload);
            received[LFR % RWS] = false;
            LFR++;
            LAF = LFR + RWS;

            // Send cumulative ACK
            Segment ackSegment = ack(LFR + 1);
            sendto(socket, &ackSegment, sizeof(Segment), 0,
                   (struct sockaddr *)&src, srcLen);
        }
    }

    return bytesReceived;
}

int32_t TCPSocket::recv(void *buffer, uint32_t length)
{
    if (socket < 0)
    {
        throw std::runtime_error("Socket not initialized");
    }

    struct sockaddr_in senderAddr;
    socklen_t senderLen = sizeof(senderAddr);
    int32_t totalReceived = 0;
    uint32_t expectedSeqNum = 0;

    std::cout << "[i] Ready to receive input from " << ip << ":" << port << std::endl;
    std::cout << "[~] [Established] Waiting for segments to be sent" << std::endl;

    while (totalReceived < length)
    {
        Segment segment;
        ssize_t received = recvfrom(socket, &segment, sizeof(segment), 0,
                                    (struct sockaddr *)&senderAddr, &senderLen);

        if (received < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                continue;
            }
            throw std::runtime_error("Failed to receive data");
        }

        if (segment.flags.FIN)
        {
            std::cout << "[i] [Closing] Received FIN request from "
                      << inet_ntoa(senderAddr.sin_addr) << ":" << ntohs(senderAddr.sin_port) << std::endl;
            std::cout << "[i] [Closing] Sending FIN-ACK request to "
                      << inet_ntoa(senderAddr.sin_addr) << ":" << ntohs(senderAddr.sin_port) << std::endl;
            break;
        }

        if (segment.seqNum == expectedSeqNum)
        {
            std::cout << "[i] [Established] [Seg " << totalReceived + 1 << "] [S="
                      << segment.seqNum << "] ACKed" << std::endl;

            size_t payloadSize = std::min(static_cast<size_t>(length - totalReceived),
                                          static_cast<size_t>(received - sizeof(Segment)));

            std::memcpy(static_cast<char *>(buffer) + totalReceived,
                        segment.payload,
                        payloadSize);

            totalReceived += payloadSize;
            expectedSeqNum++;

            Segment ackSegment;
            ackSegment.flags.ACK = 1;
            ackSegment.ackNum = expectedSeqNum;

            if (sendto(socket, &ackSegment, sizeof(ackSegment), 0,
                       (struct sockaddr *)&senderAddr, senderLen) > 0)
            {
                std::cout << "[i] [Established] [Seg " << totalReceived << "] [A="
                          << ackSegment.ackNum << "] Sent" << std::endl;
            }
        }
    }

    return totalReceived;
}

void TCPSocket::close()
{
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

    status = LISTEN;
}

uint32_t TCPSocket::generateSeqNum() {
    uint32_t random_num;
    std::ifstream urandom("/dev/urandom", std::ios::binary);
    
    if (!urandom) {
        throw std::runtime_error("Failed to open /dev/urandom");
    }
    
    urandom.read(reinterpret_cast<char*>(&random_num), sizeof(random_num));
    
    if (urandom.fail()) {
        urandom.close();
        throw std::runtime_error("Failed to read from /dev/urandom");
    }
    
    urandom.close();
    return random_num;
}