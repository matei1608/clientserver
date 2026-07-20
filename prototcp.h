#ifndef PROTOTCP_H
#define PROTOTCP_H


#define PROTO_SUBSCRIBE 0x06
#define PROTO_UNSUBSCRIBE 0x07
#define PROTO_ID 0x08
#define PROTO_EXIT 0x09

#include <cstdint>

int reading_all(int socket, void *buffer, int lung);
int sending_all(int socket, void *buffer, int len);

struct hdr_proto {
    uint8_t type;
    uint32_t len;
    uint8_t id[11];
};

#endif