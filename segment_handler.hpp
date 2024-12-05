#ifndef segment_handler_h
#define segment_handler_h

#include "segment.hpp"
#include <vector>

using namespace std;
#define MAX_TRANS_UNIT 1460
#define TCP_HEADER_LENGTH 20
#define IP_HEADER_LENGTH 20

class SegmentHandler
{
private:
    uint8_t windowSize;
    uint32_t currentSeqNum;
    uint32_t currentAckNum;
    char* dataStream;
    uint32_t dataSize;
    uint32_t dataIndex;
    int segCount;
    Segment *segmentBuffer;

    void generateSegments(int srcPort, int dstPort);

public:
    SegmentHandler();
    void setDataStream(char* dataStream, uint32_t dataSize, int srcPort, int dstPort);
    uint8_t getWindowSize();
    Segment *advanceWindow(uint8_t size);
    void setCurrentSeqnum(int seqNum) { this->currentSeqNum = seqNum; }
    void setCurrentAcknum(int ackNum) { this->currentAckNum = ackNum; }
};

#endif