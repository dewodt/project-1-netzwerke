#ifndef segment_h
#define segment_h

#define u8 uint8_t
#define u16 uint16_t
#define u32 uint32_t
#define u64 uint64_t

#include <stddef.h>
#include <stdlib.h>
#include <cstdint>

struct Segment
{
        u16 srcPort: 16;
        u16 dstPort: 16;
        u32 seqNum: 32;
        u32 ackNum: 32;
        u8 dataOffset: 4;
        u8 resrv: 4;
        
        struct 
        {
                u8 CWR: 1; u8 ECE: 1;
                u8 URG: 1; u8 ACK: 1;
                u8 PSH: 1; u8 RST: 1;
                u8 SYN: 1; u8 FIN: 1;   
        } flags;

        u16 window: 16;
        u16 checksum: 16;
        u16 urgPtr: 16;
        u8 payload[1460];

} __attribute__((packed));

/**
 * Generate Segment that contain SYN packet
 */
Segment syn(uint32_t seqNum);

/**
 * Generate Segment that contain ACK packet
 */
Segment synAck(uint32_t seqNum, uint32_t ackNum);

/**
 * Generate Segment that contain SYN-ACK packet
 */
Segment ack(uint32_t seqNum);

/**
 * Generate Segment that contain FIN packet
 */
Segment fin();

/**
 * Generate Segment that contain FIN-ACK packet
 */
Segment finAck();

// update return type as needed
u16 calculateChecksum(Segment* segPtr);

/**
 * Return a new segment with a calcuated checksum fields
 */
void updateChecksum(Segment* segPtr);

/**
 * Check if a TCP Segment has a valid checksum
 */
bool isValidChecksum(Segment* segPtr);


/**
 * generate a segment from a buffer
 */
void generateSegment(Segment* seg, char* buf, size_t size, int seqNum, int srcPort, int dstPort);

#endif