#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <winsock2.h>


int main(int argc, char **argv) {
    int PORT = 28333;

    if (argc == 2) PORT = atoi(argv[1]);
    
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

    if (listen(server_socket, 1) == SOCKET_ERROR) {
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

        char *buffer = malloc(4096);
        int n = 0;
        while (true) {
            char *part = malloc(4096);
            int recieved = recv(client, part, 4096, 0);

            if (recieved > 0) {
                memcpy(buffer + (n * 4096), part, recieved);
                if (recieved == 4096) buffer = realloc(buffer, 4096 + (n * 4096));
                if (recieved > 0 && recieved < 4096) {
                    
                    printf("The recieved buffer is - \n\n%s", buffer);
                    // this mean this will be the last pass after that connection will be closed
                    const char *response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 6\r\nConnection: close\r\n\r\nHello!";
                    send(client, response, (int)strlen(response), 0);
                    break;
                }
            } else if (recieved == 0) {
                break;
            } else if (recieved < 0) {
                fprintf(stderr, "Error in recv function - %d\n", WSAGetLastError());
                closesocket(client);
            }
            n++;
            free(part);
        }
        closesocket(client);
        free(buffer);
    }
    return 0;
}