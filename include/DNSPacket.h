#ifndef DNS_PACKET_H
#define DNS_PACKET_H

#include <cstdint>
#include <string>

#pragma pack(push, 1)
struct DNSHeader {
    uint16_t id; uint8_t rd : 1; uint8_t tc : 1; uint8_t aa : 1;
    uint8_t opcode : 4; uint8_t qr : 1; uint8_t rcode : 4;
    uint8_t cd : 1; uint8_t ad : 1; uint8_t z : 1; uint8_t ra : 1;
    uint16_t q_count; uint16_t ans_count; uint16_t auth_count; uint16_t add_count;
};
#pragma pack(pop)

std::string parse_dns_packet(char* buffer, int size);

#endif
