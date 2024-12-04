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

const int HANDSHAKE_TIMEOUT_SEC = 2000000;  // Timeout (seconds)
const int MAX_RETRIES = 10;             // Maximum number of retries

TCPSocket::TCPSocket() : port(0), segmentHandler(nullptr), status(LISTEN) {
    socket = ::socket(AF_INET, SOCK_DGRAM, 0);
}

void setSocketTimeout(int sockfd, int seconds) {
    struct timeval tv;
    tv.tv_sec = seconds;
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        throw std::runtime_error("Failed to set socket timeout");
    }
}


// TODO: implement broadcast address seeking for receiver mode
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

    // Store client port from the segment header
    int clientPort = synSegment.srcPort; // Use the source port from segment

    std::cout << "[i] [Handshake] [S=" << synSegment.seqNum << "] Received SYN request from localhost:" 
              << clientPort << std::endl;

    // Generate and send SYN-ACK
    uint32_t serverSeq = generateSeqNum();
    Segment synAckSegment = synAck(serverSeq, synSegment.seqNum + 1);
    synAckSegment.srcPort = port;  // Set source port
    synAckSegment.dstPort = clientPort;  // Set destination port
    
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
    
    if (inet_pton(AF_INET, destIP.c_str(), &destAddr.sin_addr) <= 0) {
        throw std::runtime_error("Invalid destination address");
    }

    // Send SYN
    status = SYN_SENT;
    uint32_t clientSeq = generateSeqNum();
    Segment synSegment = syn(clientSeq);
    synSegment.srcPort = port;  // Set source port
    synSegment.dstPort = destPort;  // Set destination port
    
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
    ackSegment.srcPort = port;  // Set source port
    ackSegment.dstPort = destPort;  // Set destination port
    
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


int32_t TCPSocket::recv(void* buffer, uint32_t length) {
    if (socket < 0) {
        throw std::runtime_error("Socket not initialized");
    }

    struct sockaddr_in senderAddr;
    socklen_t senderLen = sizeof(senderAddr);
    int32_t totalReceived = 0;
    uint32_t expectedSeqNum = 0;

    std::cout << "[i] Ready to receive input from " << ip << ":" << port << std::endl;
    std::cout << "[~] [Established] Waiting for segments to be sent" << std::endl;

    while (totalReceived < length) {
        Segment segment;
        ssize_t received = recvfrom(socket, &segment, sizeof(segment), 0,
                                  (struct sockaddr*)&senderAddr, &senderLen);
        
        if (received < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            throw std::runtime_error("Failed to receive data");
        }

        if (segment.flags.FIN) {
            std::cout << "[i] [Closing] Received FIN request from " 
                      << inet_ntoa(senderAddr.sin_addr) << ":" << ntohs(senderAddr.sin_port) << std::endl;
            std::cout << "[i] [Closing] Sending FIN-ACK request to "
                      << inet_ntoa(senderAddr.sin_addr) << ":" << ntohs(senderAddr.sin_port) << std::endl;
            break;
        }

        if (segment.seqNum == expectedSeqNum) {
            std::cout << "[i] [Established] [Seg " << totalReceived + 1 << "] [S="
                      << segment.seqNum << "] ACKed" << std::endl;
            
            size_t payloadSize = std::min(static_cast<size_t>(length - totalReceived),
                                        static_cast<size_t>(received - sizeof(Segment)));
            
            std::memcpy(static_cast<char*>(buffer) + totalReceived,
                       segment.payload,
                       payloadSize);
            
            totalReceived += payloadSize;
            expectedSeqNum++;

            Segment ackSegment;
            ackSegment.flags.ACK = 1;
            ackSegment.ackNum = expectedSeqNum;
            
            if (sendto(socket, &ackSegment, sizeof(ackSegment), 0,
                      (struct sockaddr*)&senderAddr, senderLen) > 0) {
                std::cout << "[i] [Established] [Seg " << totalReceived << "] [A="
                          << ackSegment.ackNum << "] Sent" << std::endl;
            }
        }
    }

    return totalReceived;
}

void TCPSocket::close() {
    if (socket >= 0) {
        ::close(socket);
        socket = -1;
    }

    if (segmentHandler) {
        delete segmentHandler;
        segmentHandler = nullptr;
    }

    status = LISTEN;
}


uint32_t TCPSocket::generateSeqNum() {
    std::random_device rd;
    std::mt19937 gen(rd());
    auto timeNow = std::chrono::high_resolution_clock::now();
    auto timeSeed = timeNow.time_since_epoch().count();
    
    gen.seed(rd() ^ static_cast<uint32_t>(timeSeed));
    std::uniform_int_distribution<uint32_t> dis(1, UINT32_MAX);
    
    return dis(gen);
}