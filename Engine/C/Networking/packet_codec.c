#include "packet_codec.h"

int gambit_packet_encode(const GambitPacket *p,
                         unsigned char *out, size_t capacity) {
    size_t length;
    if (!p || !out || p->payload_size > sizeof(p->payload)) return -1;
    length = 8 + p->payload_size;
    if (capacity < length) return -1;

    out[0] = (unsigned char)(p->type >> 8);
    out[1] = (unsigned char)p->type;
    out[2] = (unsigned char)(p->sequence >> 24);
    out[3] = (unsigned char)(p->sequence >> 16);
    out[4] = (unsigned char)(p->sequence >> 8);
    out[5] = (unsigned char)p->sequence;
    out[6] = (unsigned char)(p->payload_size >> 8);
    out[7] = (unsigned char)p->payload_size;

    for (size_t i = 0; i < p->payload_size; ++i)
        out[8 + i] = p->payload[i];

    return (int)length;
}

int gambit_packet_decode(const unsigned char *in,
                         size_t length, GambitPacket *p) {
    if (!in || !p || length < 8 || length > GAMBIT_PACKET_MAX_SIZE)
        return -1;

    uint16_t size = (uint16_t)(((uint16_t)in[6] << 8) | in[7]);
    if ((size_t)size != length - 8 || size > sizeof(p->payload))
        return -1;

    p->type = (uint16_t)(((uint16_t)in[0] << 8) | in[1]);
    p->sequence = ((uint32_t)in[2] << 24) |
                  ((uint32_t)in[3] << 16) |
                  ((uint32_t)in[4] << 8) | in[5];
    p->payload_size = size;

    for (size_t i = 0; i < size; ++i)
        p->payload[i] = in[8 + i];

    return 0;
}
