#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include "../include/DNSPacket.h"

std::string read_dns_name(char* reader, char* buffer, int& count) {
    std::string name = "";
    char* ptr = reader;
    count = 0; 

    while (*ptr != 0) {
        unsigned char len = (unsigned char)*ptr;
        
        if (len >= 192) { 
            count += 2;
            return name; 
        }

        ptr++; count++; 
        
        for(int i = 0; i < len; i++) {
            name += *ptr;
            ptr++; count++;
        }
        
        if (*ptr != 0) name += ".";
    }
    count++; 
    return name;
}

std::string parse_dns_packet(char* buffer, int size) {
    if(size < sizeof(DNSHeader)) return "";

    DNSHeader* header = (DNSHeader*)buffer;
    uint16_t questions = ntohs(header->q_count);

    if (questions == 0) return "";

    char* qname = buffer + sizeof(DNSHeader); 
    int bytes_read = 0;
    
    std::string domain = read_dns_name(qname, buffer, bytes_read);
    
    std::cout << "   [QUERY] Perguntaram por: " << domain << std::endl;
    return domain;
}
