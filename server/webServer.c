#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <winsock2.h>

// helper function to check \r\n\r\n
static int contains_header_end(const char *buf, size_t len) {
    if (len < 4) return 0;
    for (size_t i = 0; i + 4 <= len; i++) {
        if (buf[i] == '\r' && buf[i+1] == '\n' && buf[i+2] == '\r' && buf[i+3] == '\n')
            return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    int PORT = 28333;

    if (argc == 2) PORT = atoi(argv[1]);
    
    // this is the response the server will give
    
    WSADATA wsa;
    // WSAStartup returns 0 when it suceeds
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed - %d\n", WSAGetLastError());
        return 1;
    }

    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket == INVALID_SOCKET) {
        fprintf(stderr, "Server socket failed - %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    struct sockaddr_in server_address = {0};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_socket, (const struct sockaddr *)&server_address, sizeof(server_address)) == SOCKET_ERROR) {
        fprintf(stderr, "Binding failed - %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        fprintf(stderr, "Server listen failed - %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    printf("Listening for a client on port %d ...\n", PORT);

    // this ensures that the server listens forever, until it is stopped
    while (1) {
        SOCKET client = accept(server_socket, NULL, NULL);
        if (client == INVALID_SOCKET) {
            fprintf(stderr, "Client socket accept failed - %d\n", WSAGetLastError());
            closesocket(server_socket);
            WSACleanup();
            return 1;
        }

        size_t capacity = 4096;
        size_t size = 0;
        char *buffer = malloc(4096);
        if (buffer == NULL) {
            fprintf(stderr, "Memory allocation failed.\n");
            closesocket(client);
            closesocket(server_socket);
            WSACleanup();
            return 1;
        }

        while (true) {
            // the capacity is not enough
            if ((capacity - size) < 4096) {
                capacity = capacity * 2;
                char *temp = realloc(buffer, capacity);
                if (temp == NULL) {
                    fprintf(stderr, "Memory allocation failed.\n");
                    closesocket(client);
                    closesocket(server_socket);
                    WSACleanup();
                    return 1;
                } else buffer = temp;
            }

            int byte_recieved = recv(client, buffer + size, 4096, 0);
            if (byte_recieved > 0) {
                size += byte_recieved;

                if (contains_header_end(buffer, size)) {
                    const char *response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 6\r\nConnection: close\r\n\r\nHello!";
                    send(client, response, (int)strlen(response), 0);
                    break;
                }
            }
            else if (byte_recieved == 0) break;
            else if (byte_recieved < 0) {
                fprintf(stderr, "Error in recv function - %d\n", WSAGetLastError());
                break;
            }
        }
        buffer[size] = '\0';
        free(buffer);
        closesocket(client);
    }
    return 0;
}