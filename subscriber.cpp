#include <bits/stdc++.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <poll.h>
#include "prototcp.h"
using namespace std;
int main(int argc, char* argv[]) {
    struct sockaddr_in adresa_server;
    int socket_client;
    int arg_port;
    char arg_ip[100];
    // buffering dezactivat
    setvbuf(stdout, NULL, _IONBF, BUFSIZ);

    // setam adresa server
    memset(&adresa_server, 0, sizeof(struct sockaddr_in));
    adresa_server.sin_family = AF_INET;
    
    // setam id, ip, port
    char id[12];
    strcpy(id, argv[1]);
    strcpy(arg_ip, argv[2]);
    arg_port = atoi(argv[3]);
    adresa_server.sin_port = htons(arg_port);
    adresa_server.sin_addr.s_addr = inet_addr(arg_ip);

    // socket
    socket_client = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_client < 0) {
        return -1;
    }

    // connect
    if (connect(socket_client, (struct sockaddr *)&adresa_server, 
        sizeof(adresa_server)) < 0) {
        return -1;
    }

    //trimitere id catre server
    char buffer[2000];
    memset(buffer, 0, 2000);
    struct hdr_proto *header = (struct hdr_proto *)buffer;
    header->type = PROTO_ID;
    header->len = 0;
    memcpy(header->id, id, strlen(id) + 1);
    if(sending_all(socket_client, buffer, sizeof(hdr_proto)) < 0){
        
        return -1;
    }
    
    // facem multiplexare
    struct pollfd fds[10];
    int num_fds;
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = socket_client;
    fds[1].events = POLLIN;
    num_fds = 2;

    while(1) {
        poll(fds, num_fds, -1);
        if ((fds[0].revents & POLLIN) != 0) {
            // primim input de la tastatura
            // verificam daca primim subscribe, unsubscribe sau exit
            // citim de la tastatura
            char mesaj[100];
            if (read(fds[0].fd, mesaj, 100) < 0) {
                return -1;
            }
            // iau primul cuvant din mesaj
            int k = 0;
            char primul_cuvant[100], cuvant2[2000];
            while(mesaj[k] != ' ' && mesaj[k] != '\n')
                k++;
            strncpy(primul_cuvant, mesaj, k);
            primul_cuvant[k] = '\0';
            if (strcmp(primul_cuvant, "exit") == 0) {
                char buffer[2000];
                struct hdr_proto *header = (struct hdr_proto *)buffer;
                memcpy(header->id, id, strlen(id) + 1);
                header->type = PROTO_EXIT;
                header->len = 0;
                int rc = sending_all(socket_client, buffer, sizeof(hdr_proto));
                if (rc < 0) {
                    close(socket_client);
                    return -1;
                }
                exit(0);
            }
            // verific daca primesc subscribe
            if (!strcmp(primul_cuvant, "subscribe")) {
                strcpy(cuvant2, mesaj + k + 1);
                k = 0;
                while(cuvant2[k] != ' ' && cuvant2[k] != '\n') k++;
                cuvant2[k] = '\0';
                // ne creem mesajul pentru server
                char bufsub[2000];
                memset(bufsub, 0, 2000);
                struct hdr_proto *hdrsub = (struct hdr_proto *)bufsub;
                hdrsub->type = PROTO_SUBSCRIBE;
                hdrsub->len = htonl(strlen(cuvant2) + 1);
                memcpy(hdrsub->id, (char *)id, strlen(id) + 1);
                memcpy(bufsub + sizeof(hdr_proto), cuvant2, strlen(cuvant2) + 1);
                if(sending_all(socket_client, bufsub, sizeof(hdr_proto) + strlen(cuvant2) + 1) < 0){
                    
                    return -1;
                }
                cout << "Subscribed to topic " << cuvant2<<'\n';
            }
            // verific daca primesc subscribe sau unsubscribe
            if (!strcmp(primul_cuvant, "unsubscribe")) {
                strcpy(cuvant2, mesaj + k + 1);
                k = 0;
                while(cuvant2[k] != ' ' && cuvant2[k] != '\n') k++;
                cuvant2[k] = '\0';
                // ne creem mesajul pentru server
                char bufsub[2000];
                memset(bufsub, 0, 2000);
                struct hdr_proto *hdrsub = (struct hdr_proto *)bufsub;
                hdrsub->type = PROTO_UNSUBSCRIBE;
                hdrsub->len = htonl(strlen(cuvant2) + 1);
                memcpy(hdrsub->id, (char *)id, strlen(id) + 1);
                memcpy(bufsub + sizeof(hdr_proto), cuvant2, strlen(cuvant2) + 1);
                if(sending_all(socket_client, bufsub, sizeof(hdr_proto) + strlen(cuvant2) + 1) < 0){
                    return -1;
                }
                cout << "Unsubscribed from topic " << cuvant2<<'\n';
            }
        }
        if ((fds[1].revents & POLLIN) != 0) {
            // primim mesaj de la server
            // verific daca e exit
            int size1;
            char buffer1[2000];
            memset(buffer1, 0, 2000);
            size1 = reading_all(fds[1].fd, buffer1, sizeof(struct hdr_proto));
            if (size1 <= 0) {
                close(fds[1].fd);
                exit(1);
            }
            struct hdr_proto *header1 = (struct hdr_proto *)buffer1;
            // verific daca serverul i-a spus clientului sa se opreasca
            if (header1->type == PROTO_EXIT) {
                close(socket_client);
                exit(0);
            }
            // verific daca serverul mi-a trimis un mesaj udp
            if (header1->type == PROTO_SUBSCRIBE) {
                int len = ntohl(header1->len);
                char mesaj[2000];
                size1 = reading_all(fds[1].fd, mesaj, len);
                if (size1 <= 0) {
                    close(fds[1].fd);
                    exit(1);
                }
                cout<<mesaj<<'\n';
            }
        }
    }
    return 0;
}