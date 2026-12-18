#ifndef GAMBIT_PACKET_CODEC_H
#define GAMBIT_PACKET_CODEC_H

#include <stddef.h>
#include <stdint.h>

#define GAMBIT_PACKET_MAX_SIZE 1024

typedef struct {
    uint16_t type;
    uint32_t sequence;
    uint16_t payload_size;
    unsigned char payload[GAMBIT_PACKET_MAX_SIZE - 8];
} GambitPacket;

int gambit_packet_encode(const GambitPacket *packet,
                         unsigned char *output, size_t capacity);
int gambit_packet_decode(const unsigned char *input,
                         size_t length, GambitPacket *packet);

#endif
