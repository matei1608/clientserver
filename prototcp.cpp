#include "prototcp.h"

#include <sys/types.h>
#include <sys/socket.h>

int reading_all(int socket, void *buffer, int lung) {
    int ramasi = (int)lung;
    int primiti = 0;
    char *buff = (char *)buffer;
    while(ramasi) {
        size_t rc = recv(socket, buff + primiti, ramasi, 0);
        if (rc < 0) {
            return -1;
        } else if (rc == 0) {
            return primiti;
        }
        primiti += (int)rc;
        ramasi -= (int)rc;
    }
    return primiti;
}

int sending_all(int socket, void *buffer, int len) {
    int trimisi = 0;
    int ramasi = (int)len;
    char *buff = (char *)buffer;
    while(ramasi) {
        size_t rc = send(socket, buff + trimisi, ramasi, 0);
        if (rc < 0)
            return -1;
        else {
            trimisi += (int)rc;
            ramasi -= (int)rc;
        }
    }
    return trimisi;
}