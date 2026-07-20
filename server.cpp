#include <bits/stdc++.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <poll.h>
#include "prototcp.h"
using namespace std;
unordered_map<string, int> clienti;
unordered_map<string, unordered_set<string>> topice;

void potrivire(char *topic, char *rezultat) {
    string cautat(topic);
    for(const auto & [ident, lista] : topice) {
        for (const auto & intrare : lista) {
            if (cautat == intrare) {
                auto ff = clienti.find(ident);
                if (ff != clienti.end()) {
                    int socket = ff->second;

                    char mesaj[2000];
                    memset(mesaj, 0, 2000);
                    struct hdr_proto* header = (struct hdr_proto *)mesaj;
                    header->type = PROTO_SUBSCRIBE;
                    header->len = htonl(strlen(rezultat) + 1);
                    memcpy(mesaj + sizeof(struct hdr_proto), rezultat, strlen(rezultat) + 1);

                    int rc = sending_all(socket, mesaj, sizeof(struct hdr_proto) + strlen(rezultat) + 1);
                    if (rc <= 0) {
                        exit(1);
                    }
                }
                break;
            }
        }
    }
}
int main(int argc, char* argv[]) {
    struct sockaddr_in adresa_client, adresa_server;
    int socket_TCP_pasiv, socket_UDP, socket_client;
    int arg_port;
    vector<struct pollfd> pfiled;
    int adresa_len;

    // buffering dezactivat
    setvbuf(stdout, NULL, _IONBF, BUFSIZ);
    // setam adresa server
    memset(&adresa_server, 0, sizeof(struct sockaddr_in));
    memset(&adresa_client, 0, sizeof(struct sockaddr_in));
    adresa_server.sin_family = AF_INET;
    arg_port = atoi(argv[1]);
    adresa_server.sin_port = htons(arg_port);
    adresa_server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // setam TCP:
    // creem socket
    socket_TCP_pasiv = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_TCP_pasiv < 0) {
        return -1;
    }
    // bind socket
    if (bind(socket_TCP_pasiv, (struct sockaddr *)&adresa_server, 
        sizeof(adresa_server)) < 0) {
        return -1;
    }
    // listen socket
    if (listen(socket_TCP_pasiv, 100) < 0) {
        return -1;
    }

    // setam UDP
    // socket
    socket_UDP = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_UDP < 0) {
        return -1;
    }
    // bind socket
    if (bind(socket_UDP, (struct sockaddr *)&adresa_server, 
        sizeof(adresa_server)) < 0) {
        return -1;
    }

    // multiplexare poll
    pfiled.push_back({STDIN_FILENO, POLLIN, 0});
    pfiled.push_back({socket_TCP_pasiv, POLLIN, 0});
    pfiled.push_back({socket_UDP, POLLIN, 0});
    while (1) {
        poll(pfiled.data(), pfiled.size(), -1);
        if ((pfiled[0].revents & POLLIN) != 0) {
            // primesc input de la tastatura
            char mesaj[100];
            if (read(pfiled[0].fd, mesaj, 100) < 0) {
                return -1;
            }
            //sterg '\n'
            int pozz = strcspn(mesaj, "\n");
            mesaj[pozz] = 0;
            // verific daca primesc mesajul exit
            if (strcmp(mesaj, "exit") == 0) {
                //inchidem conexiunile TCP active
                for (int i = 3; i < (int)pfiled.size(); i++) {
                    char buf2[2000];
                    memset(buf2, 0, 2000);
                    struct hdr_proto *header2 = (struct hdr_proto *)buf2;
                    header2->type = PROTO_EXIT;
                    header2->len = 0;
                    if(sending_all(pfiled[i].fd, buf2, sizeof(hdr_proto)) < 0){
                        return -1;
                    }
                    close(pfiled[i].fd);
                }
                for (int i = 1; i < 3; i++)
                    close(pfiled[i].fd);
                exit(0);
            }
        }
        else if ((pfiled[1].revents & POLLIN) != 0) {
            // conexiune noua la listen
            // dau accept si adaug in pfiled noul socket si in MAP
            adresa_len = sizeof(adresa_client);
            socket_client = accept(pfiled[1].fd, 
                            (struct sockaddr *)&adresa_client, 
                            (socklen_t *)&adresa_len);
            if (socket_client < 0) {
                return -1;
            }
            // citest id
            int size;
            char buffer[2000];
            memset(buffer, 0, 2000);
            struct hdr_proto *header = (struct hdr_proto *)buffer;
            size = reading_all(socket_client, buffer, sizeof(struct hdr_proto));
            if (size <= 0) {
                close(socket_client);
                continue;
            }
            // verific daca mi s-a trimis un ID
            if (header->type == PROTO_ID) {
                string id((char *)header->id);
                // verific daca id-ul este deja adaugat
                auto ff = clienti.find(id);
                if (ff == clienti.end()) {
                    // adaug in pfiled
                    pfiled.push_back({socket_client, POLLIN, 0});
                    // adaug in MAP
                    clienti.insert({id, socket_client});

                    cout << "New client " << id << " connected from " 
                        << inet_ntoa(adresa_client.sin_addr) << ":" 
                        << ntohs(adresa_client.sin_port) << ".\n";
                }
                else {
                    // id deja adaugat
                    cout << "Client " << id << " already connected.\n";
                    close(socket_client);
                }
            }
        }
        else if ((pfiled[2].revents & POLLIN) != 0) {
            // conexiune UDP
            struct sockaddr_in adresa_UDP;
            socklen_t lungime_UDP;
            char buffer_UDP[2000];
            lungime_UDP = sizeof(adresa_UDP);
            int rc = recvfrom(socket_UDP, buffer_UDP, sizeof(buffer_UDP), 
                            0, (struct sockaddr *)&adresa_UDP, &lungime_UDP);
            if (rc <= 0) {
                return -1;
            }
            // extragem datele din mesajul UDP: topic, tip_date, continut
            char topic[55];
            int lung_topic = 0;
            while (lung_topic < 50 && buffer_UDP[lung_topic] != '\0')
                lung_topic++;
            memcpy(topic, buffer_UDP, lung_topic);
            topic[lung_topic] = '\0';
            // extragem tip_date
            // sarim '\0' daca lung_topic < 50
            lung_topic = 50;

            char rezultat[2000];
            memset(rezultat, 0, 2000);
            strcat(rezultat, inet_ntoa(adresa_UDP.sin_addr));
            strcat(rezultat, ":");
            char numar_in_char[20];
            memset(numar_in_char, 0, 20);
            snprintf(numar_in_char, sizeof(numar_in_char), "%d", ntohs(adresa_UDP.sin_port));
            strcat(rezultat, numar_in_char);
            // lipim topic
            strcat(rezultat, " - ");
            strcat(rezultat, topic);
            strcat(rezultat, " - ");
            if (buffer_UDP[lung_topic] == 0) {
                // int
                lung_topic++;
                char semn = buffer_UDP[lung_topic];
                uint32_t numar;
                memcpy(&numar, buffer_UDP + lung_topic + 1, sizeof(uint32_t));
                int numar_final = ntohl(numar);
                if (semn == 1)
                    numar_final = numar_final * -1;
                // lipim tip date
                strcat(rezultat, "INT - ");
                // lipim valoarea mesaj
                memset(numar_in_char, 0, 20);
                snprintf(numar_in_char, sizeof(numar_in_char), "%d", numar_final);
                strcat(rezultat, numar_in_char);
                strcat(rezultat, "\0");
            }
            else if (buffer_UDP[lung_topic] == 1) {
                // SHORT_REAL
                lung_topic++;
                uint16_t numar;
                memcpy(&numar, buffer_UDP + lung_topic, sizeof(uint16_t));
                unsigned short int numar_final = ntohs(numar);                                  
                // lipim tip date
                strcat(rezultat, "SHORT_REAL - ");
                // lipim valoarea mesaj
                memset(numar_in_char, 0, 20);
                snprintf(numar_in_char, sizeof(numar_in_char), "%d", numar_final/100);
                strcat(rezultat, numar_in_char);
                strcat(rezultat,".");
                memset(numar_in_char, 0, 20);
                snprintf(numar_in_char, sizeof(numar_in_char), "%02d", numar_final%100);
                strcat(rezultat, numar_in_char);
                strcat(rezultat, "\0");
            }
            else if (buffer_UDP[lung_topic] == 2) {
                // FLOAT
                lung_topic++;
                char semn = buffer_UDP[lung_topic];
                lung_topic++;
                uint32_t numar;
                memcpy(&numar, buffer_UDP + lung_topic, sizeof(uint32_t));
                int numar_final = ntohl(numar);
                char putere = buffer_UDP[lung_topic + 4];
                int p = 1;
                int putere_int = (int)putere;
                while (putere) {
                    putere--;
                    p *= 10;
                }
                // lipim tip date
                strcat(rezultat, "FLOAT - ");
                // lipim valoarea mesaj
                if (semn == 1) strcat(rezultat, "-");
                memset(numar_in_char, 0, 20);
                snprintf(numar_in_char, sizeof(numar_in_char), "%d", numar_final/p);
                strcat(rezultat, numar_in_char);
                if (p > 1) strcat(rezultat,".");
                memset(numar_in_char, 0, 20);
                int nr_cifre = 0;
                int copie = numar_final % p;
                while (copie) {
                    copie = copie / 10;
                    nr_cifre++;
                }
                // daca am mai putine cifre in nr decat puterea la care 
                // trebuie impartit
                while(nr_cifre < putere_int) {
                    strcat(rezultat, "0");
                    nr_cifre++;
                }
                
                snprintf(numar_in_char, sizeof(numar_in_char), "%d", numar_final%p);
                if (p > 1) strcat(rezultat, numar_in_char);
                strcat(rezultat, "\0");
            }
            else if (buffer_UDP[lung_topic] == 3) {
                int k = lung_topic + 1;
                while (k - lung_topic - 1 < 1500 && buffer_UDP[k] != '\0' && k < rc)
                    k++;
                char sir[1505];
                memcpy(sir, buffer_UDP + lung_topic + 1, k - lung_topic - 1);
                sir[k - lung_topic - 1] = '\0';
                strcat(rezultat, "STRING - ");
                strcat(rezultat, sir);
                strcat(rezultat, "\0");
            }
            //facem matching intre topic si topicele id-urilor
            potrivire(topic, rezultat);
        }
        else {
            // mesaj de la conexiune deja realizata
            // caut conexiunea
            int k = 3;
            while (k < (int)pfiled.size() && (pfiled[k].revents & POLLIN) == 0) k++;
            if (k < (int)pfiled.size()) {
                int size;
                char buffer[2000];
                memset(buffer, 0, 2000);
                size = reading_all(pfiled[k].fd, buffer, sizeof(struct hdr_proto));
                if (size <= 0) {
                    close(pfiled[k].fd);
                    continue;
                }
                struct hdr_proto *header = (struct hdr_proto *)buffer;
                char payload[2000];
                memset(payload, 0, 2000);
                uint32_t len = ntohl(header->len);
                if (len > 0) {
                    size = reading_all(pfiled[k].fd, payload, len);
                    if (size <= 0) {
                        close(pfiled[k].fd);
                        continue;
                    }
                }
                if (header->type == PROTO_SUBSCRIBE) {
                    string string_id((char *)header->id);
                    topice[string_id].insert(payload);
                }
                if (header->type == PROTO_UNSUBSCRIBE) {
                    string string_id((char *)header->id);
                    topice[string_id].erase(payload);
                }
                if (header->type == PROTO_EXIT) {
                    cout<<"Client " << header->id << " disconnected.\n";
                    // sterg din mapul clienti, id-ul si socket-ul
                    string string_id((char *)header->id);
                    auto findd = clienti.find(string_id);
                    if (findd != clienti.end()) {
                        // scot din pfiled socketul
                        int socket_sters = clienti[string_id];
                        int k;
                        for (k = 0; k < (int)pfiled.size(); k++) {
                            if (pfiled[k].fd == socket_sters)
                                break;
                        }
                        pfiled.erase(pfiled.begin() + k);
                        // scot id-ul din mapul clienti
                        clienti.erase(findd);
                        // inchide socket-ul
                        close(socket_sters);
                    }
                }
            }
        }
    }
    return 0;
}