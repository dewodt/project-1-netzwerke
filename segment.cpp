#include <string.h>
#include <stdlib.h>
#include <filesystem>
#include "segment.hpp"

#define MAX_TRANS_UNIT 1500
#define TCP_HEADER_LENGTH 20
#define IP_HEADER_LENGTH 20

Segment syn(u32 seqNum)
{
        Segment res;
        memset(&res, 0, sizeof(res));
        res.seqNum = seqNum;
        res.flags.SYN = 1;
        updateChecksum(&res);
        return res;
}

Segment synAck(u32 seqNum, u32 ackNum)
{
        Segment res;
        memset(&res, 0, sizeof(res));
        res.seqNum = seqNum;
        res.ackNum = ackNum;
        res.flags.ACK = res.flags.SYN = 1;
        updateChecksum(&res);
        return res;
}

Segment ack(uint32_t ackNum)
{
        Segment res;
        memset(&res, 0, sizeof(res));
        res.ackNum = ackNum;
        res.flags.ACK = 1;
        updateChecksum(&res);
        return res;
}

Segment fin()
{
        Segment res;
        memset(&res, 0, sizeof(res));
        res.flags.FIN = 1;
        updateChecksum(&res);
        return res;
}

Segment finAck()
{
        Segment res;
        memset(&res, 0, sizeof(res));
        res.flags.FIN = res.flags.ACK = 1;
        updateChecksum(&res);
        return res;
}

u16 calculateChecksum(Segment* segPtr)
{
        u16 prevChecksum = segPtr->checksum;
        segPtr->checksum = 0; // checksum is zeroed when calculating
        u16 res = 0;
        u16* ptr = (u16*) segPtr;
        for (size_t i = 0; i < (MAX_TRANS_UNIT - IP_HEADER_LENGTH - TCP_HEADER_LENGTH) / 2; ++i) 
                res += ptr[i];
        segPtr->checksum = prevChecksum;
        return res;
}

bool isValidChecksum(Segment* segPtr)
{
        return segPtr->checksum == calculateChecksum(segPtr);
}

void updateChecksum(Segment* segPtr)
{
        segPtr->checksum = calculateChecksum(segPtr);
}

void generateSegment(Segment* seg, char* buf, size_t size, int seqNum, int srcPort, int dstPort)
{
        memset(seg, 0, sizeof(Segment));
        seg->seqNum = seqNum;
        seg->srcPort = srcPort;
        seg->dstPort = dstPort;
        memcpy(seg->payload, buf, size);

        updateChecksum(seg);
}