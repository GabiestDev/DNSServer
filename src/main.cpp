#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <map>
#include <set>
#include <string>
#include "../include/DNSPacket.h"

#define PORT 8888
#define UPSTREAM_DNS_IP "8.8.8.8"
#define UPSTREAM_DNS_PORT 53
#define BUFFER_SIZE 512

std::map<std::string, std::string> dns_records;
std::set<std::string> blacklist; 


void load_blacklist() {
    std::ifstream file("blacklist.txt");
    if (!file.is_open()) return;
    std::string domain;
    int count = 0;
    while (file >> domain) {
        blacklist.insert(domain);
        count++;
    }
    std::cout << "[INIT] Blacklist carregada com " << count << " dominios proibidos pelo Mirandão." << std::endl;
    file.close();
}

void load_dns_records() {
    std::ifstream file("dns.txt");
    if (!file.is_open()) return;
    std::string domain, ip;
    while (file >> domain >> ip) dns_records[domain] = ip;
    file.close();
}

int query_upstream_server(char* query_buffer, int query_size, char* response_buffer) {
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    DWORD timeout = 2000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    sockaddr_in dest;
    dest.sin_family = AF_INET;
    dest.sin_port = htons(UPSTREAM_DNS_PORT);
    inet_pton(AF_INET, UPSTREAM_DNS_IP, &dest.sin_addr);

    sendto(sock, query_buffer, query_size, 0, (sockaddr*)&dest, sizeof(dest));

    int dest_len = sizeof(dest);
    int n = recvfrom(sock, response_buffer, BUFFER_SIZE, 0, (sockaddr*)&dest, &dest_len);

    closesocket(sock);
    return n;
}

void write_short(char* buffer, int index, uint16_t value) {
    buffer[index] = (value >> 8) & 0xFF; buffer[index + 1] = value & 0xFF;
}
void write_long(char* buffer, int index, uint32_t value) {
    buffer[index] = (value >> 24) & 0xFF; buffer[index + 1] = (value >> 16) & 0xFF;
    buffer[index + 2] = (value >> 8) & 0xFF; buffer[index + 3] = value & 0xFF;
}

int main() {
    load_dns_records();
    load_blacklist(); 

    WSADATA wsaData; WSAStartup(MAKEWORD(2, 2), &wsaData);
    SOCKET sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in server_addr = {0}, client_addr;
    server_addr.sin_family = AF_INET; server_addr.sin_addr.s_addr = INADDR_ANY; server_addr.sin_port = htons(PORT);
    
    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Erro Bind" << std::endl; return 1;
    }

    std::cout << "=== MIRANDEX DNS FIREWALL RODANDO (PORTA " << PORT << ") ===" << std::endl;

    char buffer[BUFFER_SIZE];
    char upstream_buffer[BUFFER_SIZE];
    int client_len = sizeof(client_addr);

    while (true) {
        int n = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr*)&client_addr, &client_len);
        if (n > 0) {
            std::string requested_domain = parse_dns_packet(buffer, n);
            
            if (blacklist.count(requested_domain)) {
                std::cout << "    [BLOQUEADO] Tentativa de acesso a: " << requested_domain << std::endl;
                
                buffer[2] = 0x81; buffer[3] = 0x80;
                buffer[6] = 0x00; buffer[7] = 0x01;
                int p_end = n;
                write_short(buffer, p_end, 0xC00C); p_end += 2;
                write_short(buffer, p_end, 1); p_end += 2;
                write_short(buffer, p_end, 1); p_end += 2;
                write_long(buffer, p_end, 60); p_end += 4;
                write_short(buffer, p_end, 4); p_end += 2;
                
                buffer[p_end++] = 0; buffer[p_end++] = 0; buffer[p_end++] = 0; buffer[p_end++] = 0;
                
                sendto(sockfd, buffer, p_end, 0, (struct sockaddr*)&client_addr, client_len);
                continue; 
            }

            if (dns_records.count(requested_domain)) {
                std::string ip_result = dns_records[requested_domain];
                std::cout << "    [LOCAL] " << requested_domain << " -> " << ip_result << std::endl;

                buffer[2] = 0x81; buffer[3] = 0x80;
                buffer[6] = 0x00; buffer[7] = 0x01;
                int p_end = n;
                write_short(buffer, p_end, 0xC00C); p_end += 2;
                write_short(buffer, p_end, 1); p_end += 2;
                write_short(buffer, p_end, 1); p_end += 2;
                write_long(buffer, p_end, 60); p_end += 4;
                write_short(buffer, p_end, 4); p_end += 2;
                inet_pton(AF_INET, ip_result.c_str(), &buffer[p_end]);
                p_end += 4;
                sendto(sockfd, buffer, p_end, 0, (struct sockaddr*)&client_addr, client_len);
            } 
            else {
                std::cout << "    [INTERNET] Buscando " << requested_domain << "..." << std::endl;
                int up_size = query_upstream_server(buffer, n, upstream_buffer);
                if (up_size > 0) {
                    sendto(sockfd, upstream_buffer, up_size, 0, (struct sockaddr*)&client_addr, client_len);
                }
            }
        }
    }
    return 0;
}
