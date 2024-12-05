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
#include <bits/stdc++.h>
#include <fcntl.h>

const int HANDSHAKE_TIMEOUT_SEC = 2000000; // Timeout (seconds)
const int MAX_RETRIES = 10;                // Maximum number of retries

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
pair<struct sockaddr_in, int> TCPSocket::listen() {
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

    int clientPort = -1;
    status = LISTEN;
    std::cout << "[i] Listening to the broadcast port for clients." << std::endl;

    struct sockaddr_in clientAddr;
    socklen_t addrLen = sizeof(clientAddr);
    bool handshakeComplete = false;
    int handshakeRetries = 0;

    while (!handshakeComplete && handshakeRetries < MAX_RETRIES) {
        try {
            // Wait for SYN
            Segment synSegment;
            ssize_t received = recvfrom(socket, &synSegment, sizeof(Segment), 0,
                                    (struct sockaddr*)&clientAddr, &addrLen);
                                    
            if (received < 0) {
                throw std::runtime_error("Failed to receive SYN");
            }

           if (!synSegment.flags.SYN || !isValidChecksum(&synSegment)) {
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
                    (struct sockaddr*)&clientAddr, sizeof(clientAddr)) < 0) {
                throw std::runtime_error("Failed to send SYN-ACK");
            }

            std::cout << "[i] [Handshake] [S=" << serverSeq << "] [A=" << synSegment.seqNum + 1 
                    << "] Sending SYN-ACK request to localhost:" << clientPort << std::endl;

            status = SYN_RECEIVED;
            this->segmentHandler->setCurrentSeqnum(synSegment.seqNum + 1);
            
            // Wait for ACK
            Segment ackSegment;
            received = recvfrom(socket, &ackSegment, sizeof(Segment), 0,
                            (struct sockaddr*)&clientAddr, &addrLen);
                            
            if (received < 0) {
                throw std::runtime_error("Failed to receive ACK");
            }

         if (!ackSegment.flags.ACK || !isValidChecksum(&ackSegment)) {
                throw std::runtime_error("Invalid ACK segment");
            }

            std::cout << "[+] [Handshake] [A=" << ackSegment.ackNum 
                    << "] Received ACK request from localhost:" << clientPort << std::endl;

            handshakeComplete = true;
            status = ESTABLISHED;
            std::cout << "[i] Sending input to localhost:" << clientPort << std::endl;

        } catch (const std::runtime_error& e) {
            handshakeRetries++;
            std::cout << "[!] Handshake attempt " << handshakeRetries << " failed: " << e.what() << std::endl;
            
            if (handshakeRetries < MAX_RETRIES) {
                std::cout << "[i] Retrying handshake..." << std::endl;
                sleep(1);
            } else {
                status = LISTEN;
                throw std::runtime_error("Handshake failed after maximum retries");
            }
        }
    }

    if(handshakeComplete){
        /// Return the connected client port
        assert (clientPort >= 0 and clientPort <= 65535);
        return make_pair(clientAddr, clientPort);
    }
}

void TCPSocket::init_client(string destIP, int32_t destPort, void* dataStream, uint32_t dataSize) {
    if (socket < 0) {
        throw std::runtime_error("Socket not initialized");
    }

    // Enable broadcast capability
    int broadcastEnable = 1;
    if (setsockopt(socket, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        throw std::runtime_error("Failed to enable broadcast");
    }

    struct sockaddr_in destAddr;
    std::memset(&destAddr, 0, sizeof(destAddr));
    destAddr.sin_family = AF_INET;
    destAddr.sin_port = htons(destPort);

    // ! THIS IS MUST TO IMPLEMENT
    // Try to use broadcast 
    if (destIP == "255.255.255.255") {
        destAddr.sin_addr.s_addr = INADDR_BROADCAST;
        
        std::cout << "[i] Starting broadcast seeking for active senders on port " << destPort << std::endl;
        
        int seqNum = generateSeqNum();
        this->segmentHandler->setCurrentSeqnum(seqNum);
        Segment discoverySegment = syn(seqNum);
        discoverySegment.srcPort = port;
        discoverySegment.dstPort = destPort;
        updateChecksum(&discoverySegment);

        int seekRetries = 0;
        bool senderFound = false;
        
        while (seekRetries < MAX_RETRIES && !senderFound) {
            if (sendto(socket, &discoverySegment, sizeof(Segment), 0,
                    (struct sockaddr*)&destAddr, sizeof(destAddr)) < 0) {
                throw std::runtime_error("Failed to send broadcast discovery");
            }
            std::cout << "[i] Broadcasting discovery packet (attempt " << seekRetries + 1 << ")" << std::endl;

            setSocketTimeout(socket, 2);

            struct sockaddr_in senderAddr;
            socklen_t senderLen = sizeof(senderAddr);
            Segment responseSegment;
            
            ssize_t received = recvfrom(socket, &responseSegment, sizeof(Segment), 0,
                                    (struct sockaddr*)&senderAddr, &senderLen);

            if (received > 0 && responseSegment.flags.SYN && responseSegment.flags.ACK) {
                // Found active sender!
                char senderIP[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &(senderAddr.sin_addr), senderIP, INET_ADDRSTRLEN);
                std::cout << "[+] Found active sender at " << senderIP << ":" 
                         << ntohs(senderAddr.sin_port) << std::endl;

                destAddr = senderAddr;
                senderFound = true;
                destIP = senderIP; 
                continue; 
            }

            seekRetries++;
            if (seekRetries >= MAX_RETRIES) {
                throw std::runtime_error("No active senders found after maximum retries");
            }
            
            std::cout << "[!] No response, retrying... (" << seekRetries << "/" 
                     << MAX_RETRIES << ")" << std::endl;
            sleep(1);
        }
    } else {
        if (inet_pton(AF_INET, destIP.c_str(), &destAddr.sin_addr) <= 0) {
            throw std::runtime_error("Invalid destination address");
        }
    }

    bool handshakeComplete = false;
    int handshakeRetries = 0;

    while (!handshakeComplete && handshakeRetries < MAX_RETRIES) {
        try {
            // Send SYN
            status = SYN_SENT;
            // Segment discoverySegment = syn(seqNum);
            
            uint32_t clientSeq = generateSeqNum();
            this->segmentHandler->setCurrentSeqnum(clientSeq + 1);
            Segment synSegment = syn(clientSeq);
            synSegment.srcPort = port;
            synSegment.dstPort = destPort;
            updateChecksum(&synSegment);
            
            if (sendto(socket, &synSegment, sizeof(Segment), 0,
                    (struct sockaddr*)&destAddr, sizeof(destAddr)) < 0) {
                throw std::runtime_error("Failed to send SYN");
            }

            std::cout << "[i] [Handshake] [S=" << clientSeq << "] Sending SYN request to " 
                    << destIP << ":" << destPort << std::endl;

            // Wait for SYN-ACK
            Segment synAckSegment;
            socklen_t addrLen = sizeof(destAddr);
            ssize_t received = recvfrom(socket, &synAckSegment, sizeof(Segment), 0,
                                    (struct sockaddr*)&destAddr, &addrLen);
                                    
            if (received < 0) {
                throw std::runtime_error("Failed to receive SYN-ACK");
            }

            if (!synAckSegment.flags.SYN || !synAckSegment.flags.ACK || !isValidChecksum(&synAckSegment)) {
                throw std::runtime_error("Invalid SYN-ACK segment");
            }

            std::cout << "[+] [Handshake] [S=" << synAckSegment.seqNum << "] [A=" 
                    << synAckSegment.ackNum << "] Received SYN-ACK request from " 
                    << destIP << ":" << destPort << std::endl;

            // Send ACK
            Segment ackSegment = ack(synAckSegment.seqNum + 1);
            ackSegment.srcPort = port;
            ackSegment.dstPort = destPort;
            updateChecksum(&ackSegment);
            
            if (sendto(socket, &ackSegment, sizeof(Segment), 0,
                    (struct sockaddr*)&destAddr, sizeof(destAddr)) < 0) {
                throw std::runtime_error("Failed to send ACK");
            }

            std::cout << "[i] [Handshake] [A=" << ackSegment.ackNum 
                    << "] Sending ACK request to " << destIP << ":" << destPort << std::endl;

            handshakeComplete = true;
            status = ESTABLISHED;
            std::cout << "[i] Ready to receive input from " << destIP << ":" << destPort << std::endl;

        } catch (const std::runtime_error& e) {
            handshakeRetries++;
            std::cout << "[!] Handshake attempt " << handshakeRetries << " failed: " << e.what() << std::endl;
            
            if (handshakeRetries < MAX_RETRIES) {
                std::cout << "[i] Retrying handshake..." << std::endl;
                sleep(1);
            } else {
                status = LISTEN;
                throw std::runtime_error("Handshake failed after maximum retries");
            }
        }
    }
}

void TCPSocket::send(struct sockaddr_in clientAddr, int32_t port, void *dataStream, uint32_t dataSize)
{
    int ackcnt=0;
    if (status != ESTABLISHED)
    {
        throw runtime_error("Connection not established");
    }

    // Initialize the segment handler with data
    segmentHandler->setDataStream((char*) dataStream, dataSize, this->port, port);

    // Sliding window variables
    const uint32_t SWS = segmentHandler->getWindowSize();                               // Sending Window Size
    uint32_t LAR = this->segmentHandler->currentSeqNum;                                 // Last ACK Received
    uint32_t LFS = LAR;              // Last Frame Sent
    uint32_t initial_seq_num = LAR;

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
            Segment *nextSegment = segmentHandler->advanceWindow(1);
            if (nextSegment == nullptr)
                break; // No more data to send

            // Send using UDP
            sendto(socket, nextSegment, sizeof(Segment), 0,
                   (sockaddr*) &clientAddr, sizeof(clientAddr));

            // Start timer for this segment
            timers[LFS] = chrono::steady_clock::now();
            acked[LFS] = false;

            cout << "[Established] [Seg " << 1 + (LFS - initial_seq_num) / 1460 << "] " << nextSegment->seqNum << " sent" << endl;
            LFS += 1460;

            if ((LFS - LAR) / 1460 >= SWS) cout << "[Waiting] Sliding window now full. Waiting for ACK...\n";
        }

        int flags = fcntl(socket, F_GETFL, 0);
        fcntl(socket, F_SETFL, flags | O_NONBLOCK);

        while(1)
        {
            // cout << "Ayam2\n";
            // Receive ACK
            Segment ackSegment;
            sockaddr_in src;
            socklen_t srcLen = sizeof(src);

            int bytesRead = recvfrom(socket, &ackSegment, sizeof(Segment), 0,
                     (struct sockaddr *)&src, &srcLen);
            int ackExist = bytesRead  > 0;

            if (!ackExist) break;

            if (isValidChecksum(&ackSegment) && ackSegment.flags.ACK)
            {
                uint32_t ackNum = ackSegment.ackNum;
                // Mark as acknowledged
                cout << "[Recv] ACK " << ackNum << " received" << endl;
                acked[(ackNum - 1)] = true;
            }
        }
        while(acked[LAR]) LAR+=1460,ackcnt++;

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
                    cout << "[Timeout] Retransmitting segment " << i + 1 << endl;
                    Segment* retransSegment = &segmentHandler->segmentBuffer[i];
                    sendto(socket, retransSegment, sizeof(Segment), 0,
                           (struct sockaddr*) &clientAddr, sizeof(clientAddr));

                    timers[i] = now;
                }
            }
        }

        // Check if all data has been sent and acknowledged

        if (ackcnt >= segmentHandler->segCount && LAR >= LFS - 1460)
        {
            assert (ackcnt == segmentHandler->segCount);
            break;
        }
    }
}

int32_t TCPSocket::recv(void* buffer, uint32_t length)
{

    if (status != ESTABLISHED)
    {
        throw runtime_error("Connection not established");
    }

    // Sliding window variables

    const uint32_t RWS = segmentHandler->getWindowSize();                       // Receive Window Size
    uint32_t LFR = this->segmentHandler->currentSeqNum;                         // Last Frame Received
    uint32_t LAF = this->segmentHandler->currentSeqNum + (RWS - 1) * 1460;      // Largest Acceptable Frame
    u32 mxSqNacked;
    u32 mxAccFrame;
    Segment* currentSegment;

    map<uint32_t, int> received;
    map<uint32_t, Segment> receivedSegments;
    uint32_t bytesReceived = 0;

    while (bytesReceived < length && !receivedSegments[LFR - 1460].flags.FIN)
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

        // Check if segment is outside window
        if (seqNum > LAF || seqNum < LFR)
        {
            cout << "[Recv] Segment " << seqNum << " outside window" << endl;
            continue;
        }

        
        // Store segment
        if (!received[seqNum])
        {
            received[seqNum] = true;
            receivedSegments.emplace(seqNum, segment);
            cout << "[Recv] Segment " << seqNum << " accepted" << endl;
        }

        // Check for consecutive segments
        while (received[LFR])
        {
            // Copy data to buffer
            memcpy((uint8_t*) buffer + bytesReceived,
                   receivedSegments[LFR].payload,
                   sizeof(segment.payload));

            // received[LFR] = false;
            bytesReceived += sizeof(segment.payload);

            // Send cumulative ACK
            Segment ackSegment = ack(LFR + 1);
            int err = sendto(socket, &ackSegment, sizeof(Segment), 0,
                   (struct sockaddr *)&src, srcLen);
            
            if (err == -1) cout << "ACK not successfully sent\n";
            else cout << "ACK successfully sent\n";
 
            LFR += 1460;
            LAF = LFR + (RWS - 1) * 1460;
        }
    }
    return bytesReceived;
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