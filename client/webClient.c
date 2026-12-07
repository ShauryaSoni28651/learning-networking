#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

int PORT = 80;

char* get_hostname(const char *full_url) {
    const char *temp_url = full_url;
    if (strncmp("http://", temp_url, 7) == 0) {
        temp_url += 7;
    }

    const char *temp_url_end = strpbrk(temp_url, ":/");
    size_t hostname_len = temp_url_end ? (size_t)(temp_url_end - temp_url) : strlen(temp_url);

    char *hostname = malloc(hostname_len + 1);
    if (hostname != NULL) {
        memcpy(hostname, temp_url, hostname_len);
        hostname[hostname_len] = '\0';
    }

    const char *port = (temp_url_end != NULL && *temp_url_end == ':') ? temp_url_end + 1 : NULL;
    if (port) {
        PORT = atoi(port);
    }

    return hostname;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: webClient.exe <website link>");
        return 1;
    }

    // processing the argument given to connect to since in http://example.com, only example.com is the hostname
    const char *url = argv[1];
    const char *website_to_connect = get_hostname(url);

    char port_in_string[33];
    itoa(PORT, port_in_string, 10);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed.\n");
        return 1;
    }

    struct addrinfo hints = {0};
    struct addrinfo *result = NULL;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;;
    hints.ai_protocol = IPPROTO_TCP;
    
    // this give a linked list of addresses
    int status = getaddrinfo(website_to_connect, port_in_string, &hints, &result);
    if (status != 0) {
        fprintf(stderr, "getaddrinfo failed - %s", gai_strerror(status));
        WSACleanup();
        return 1;
    }

    SOCKET client_socket = INVALID_SOCKET;
    struct addrinfo *temp;

    for (temp = result; temp != NULL; temp = temp->ai_next) {
        client_socket = socket(temp->ai_family, temp->ai_socktype, temp->ai_protocol);
        if (client_socket == INVALID_SOCKET) {
            continue;
        }

        // connect give 0 when the connection is succeded
        if (connect(client_socket, temp->ai_addr, (int)temp->ai_addrlen) == 0) {
            break;
        }

        closesocket(client_socket);
        client_socket = INVALID_SOCKET;
    }
    freeaddrinfo(result);

    if (client_socket == INVALID_SOCKET) {
        fprintf(stderr, "Connection failed - %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // now the connection is done, now give requests and take responses
    // building the request string
    size_t len = strlen(website_to_connect) + sizeof("GET / HTTP/1.1\r\nHost: \r\nConnection: close\r\n\r\n") + 1; // +1 is for null terminator
    char *request = malloc(len);
    if (request == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        closesocket(client_socket);
        WSACleanup();
        return 1;
    }
    snprintf(request, len, "GET / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", website_to_connect);
    send(client_socket, request, len, 0);

    // getting the website response
    // extra line - int total_bytes_in_response = 4096;
    char *response = malloc(4096);
    int n = 0;
    while (1) {
        char *part = malloc(4096);
        int bytes_recieved = recv(client_socket, part, 4096, 0); // recv function give the number of bytes recived
        
        if (bytes_recieved > 0) {
            memcpy(response + (n * 4096), part, bytes_recieved);
            if (bytes_recieved == 4096) {
                realloc(response, 4096 + (n * 4096));
            }
        } else if (bytes_recieved == 0) {
            break;      // connection is close
        } else if (bytes_recieved < 0) {
            fprintf(stderr, "Error in recv function.\n");
            closesocket(client_socket);
            WSACleanup();
            return 1;
        }
        n++;
        free(part);
    }

    printf("%s\n", response);
    
    return 1;
}   