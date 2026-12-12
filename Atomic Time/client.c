#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <winsock2.h>
#include <ws2tcpip.h>

// helper function to get current time of the system in host seconds since 1900-01-01 00:00:00 UTC
unsigned int get_current_time_in_host_seconds() {
    time_t current_time = time(NULL);
    // The time returned by the server is the number of seconds since 1900-01-01 00:00:00 UTC
    // The time returned by time() is the number of seconds since 1970-01-01 00:00:00 UTC
    // So we need to add the difference between 1900 and 1970 in seconds to the current time
    return (int)(current_time + 2208988800U);
}


int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("Failed. Error Code: %d\n", WSAGetLastError());
        return 1;
    }

    struct addrinfo hints = {0};
    struct addrinfo *result = NULL;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    if (getaddrinfo("time.nist.gov", "37", &hints, &result) != 0) {
        printf("getaddrinfo failed. Error Code: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    SOCKET time_socket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    struct addrinfo *temp; // for traversing the linked list of addresses returned by getaddrinfo
    for (temp = result; temp != NULL; temp = temp->ai_next) {
        time_socket = socket(temp->ai_family, temp->ai_socktype, temp->ai_protocol);
        if (time_socket == INVALID_SOCKET) {
            continue;
        }

        if (connect(time_socket, temp->ai_addr, (int)temp->ai_addrlen) == 0) {
            break;
        }

        closesocket(time_socket);
        time_socket = INVALID_SOCKET;
    }
    freeaddrinfo(result);

    if (time_socket == INVALID_SOCKET) {
        printf("Connection failed. Error Code: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // no need to send anything just recieve some bytes
    unsigned char nist_time[4];
    int bytes_recieved = recv(time_socket, (char *)nist_time, sizeof(nist_time), 0);
    if (bytes_recieved < 0) {
        fprintf(stderr, "Error in recv() - %d\n", WSAGetLastError());
        closesocket(time_socket);
        WSACleanup();
        return 1;
    }

    // The time returned by the server is the number of seconds since 1900-01-01 00:00:00 UTC
    // printing the time in number of seconds
    printf("Time received: %u seconds since 1900-01-01 00:00:00 UTC\n", ntohl(*(unsigned int *)nist_time));
    printf("Current time: %u seconds since 1900-01-01 00:00:00 UTC\n", get_current_time_in_host_seconds());
    closesocket(time_socket);
    return 0;
}