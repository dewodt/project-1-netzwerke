#include "segment_handler.hpp"
#include <algorithm>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <iostream>

SegmentHandler::SegmentHandler() {
    windowSize = 7;
    currentSeqNum = 0;
    currentAckNum = 0;
    dataStream = nullptr;
    dataSize = 0;
    dataIndex = 0;
    segmentBuffer = new Segment[windowSize];
}

uint8_t SegmentHandler::getWindowSize()
{
    return windowSize;
}

void SegmentHandler::setDataStream(char* dataStream, uint32_t dataSize, int srcPort, int dstPort)
{
    this->dataStream = dataStream;
    this->dataSize = dataSize;
    this->dataIndex = 0;
    this->generateSegments(srcPort, dstPort);
}

Segment *SegmentHandler::advanceWindow(uint8_t size)
{
    if (dataIndex >= this->segCount) return nullptr;
    return &this->segmentBuffer[dataIndex++];
}

void SegmentHandler::generateSegments(int srcPort, int dstPort)
{
    int lastDataSize = dataSize % 1460;
    int segCount = (dataSize + 1460 - 1) / 1460;
    this->segCount = segCount;

    cout << "[i] [Established] SEGMENTS TO SEND: " << segCount << '\n';

    this->segmentBuffer = (Segment*) malloc (sizeof(Segment) * segCount);
    for (int i = 0; i < segCount; ++i) {

        char* buf = this->dataStream + (i * 1460);
        generateSegment(&this->segmentBuffer[i], buf, (i != segCount - 1) ? 1460 : lastDataSize, 
                        this->currentSeqNum + (i * 1460), srcPort, dstPort);
    
        if (i == segCount - 1) 
        {
            this->segmentBuffer[i].flags.FIN = 1;
            updateChecksum(&this->segmentBuffer[segCount - 1]);
        }
    
    }

}
