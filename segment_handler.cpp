#include "segment_handler.hpp"
#include <algorithm>
#include <stdlib.h>
#include <string.h>

uint8_t SegmentHandler::getWindowSize()
{
    return windowSize;
}

void SegmentHandler::setDataStream(uint8_t *dataStream, uint32_t dataSize)
{
    this->dataStream = dataStream;
    this->dataSize = dataSize;
    this->dataIndex = 0;
}

Segment *SegmentHandler::advanceWindow(uint8_t size)
{
    if (dataIndex >= dataSize)
    {
        return nullptr;
    }

    uint32_t remainingData = dataSize - dataIndex;
    uint32_t dataToSend = std::min(static_cast<uint32_t>(size), remainingData);

    Segment *res = new Segment;
    memset(res, 0, sizeof(Segment));
    res->seqNum = currentSeqNum;
    res->ackNum = currentAckNum;
    res->flags.ACK = 1;
    res->flags.PSH = 1;
    res->payload[0] = dataToSend;
    memcpy(res->payload, dataStream + dataIndex, dataToSend);
    updateChecksum(res);

    currentSeqNum += dataToSend;
    dataIndex += dataToSend;

    return res;
}

void SegmentHandler::generateSegments()
{
    while (dataIndex < dataSize)
    {
        Segment *seg = advanceWindow(MAX_TRANS_UNIT - TCP_HEADER_LENGTH - IP_HEADER_LENGTH);
        if (!seg)
            break;
        // Handle segment processing (send, store, etc.)
        delete seg;
    }
}
