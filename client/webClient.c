#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

int PORT = 80;
const char *file = NULL;

char* get_hostname(const char *full_url) {
    const char *temp_url = full_url; // url = http://localhost:28333/file1.txt
    if (strncmp("http://", temp_url, 7) == 0) {
        temp_url += 7;
    }

    // url = localhost:28333/file1.txt
    const char *hostname_end = strpbrk(temp_url, ":/");
    // hostname_end = :28333/file1.txt
    size_t hostname_len = hostname_end ? (size_t)(hostname_end - temp_url) : strlen(temp_url);

    char *hostname = malloc(hostname_len + 1);
    if (hostname == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(1);
    }
    memcpy(hostname, temp_url, hostname_len);
    hostname[hostname_len] = '\0';

    if (hostname_end == NULL) {
        // no port number and no file path
        file = NULL;
    } else if (*hostname_end == ':') {
        // it is a port number, so we need to extract it
        const char *port_start = hostname_end + 1;
        const char *port_end = strpbrk(port_start, "/");
        size_t port_len = port_end ? (size_t)(port_end - port_start) : strlen(port_start);
        char *port = malloc(port_len + 1);
        if (port == NULL) {
            fprintf(stderr, "Memory allocation failed.\n");
            exit(1);
        }
        memcpy(port, port_start, port_len);
        port[port_len] = '\0';
        PORT = atoi(port);
        free(port);

        // port_end = /file1.txt
        file = (port_end != NULL && *port_end == '/') ? port_end + 1 : NULL;
    } else if (*hostname_end == '/') {
        // no port number, but there is a file path
        file = hostname_end + 1;
    }
    return hostname;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: webClient.exe <website link>");
        return 1;
    }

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
    hints.ai_socktype = SOCK_STREAM;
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
    const char *request_path = file != NULL ? file : "";
    const char *request_format = "GET /%s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n";
    int request_length = snprintf(NULL, 0, request_format, request_path, website_to_connect);
    if (request_length < 0) {
        fprintf(stderr, "Failed to format HTTP request.\n");
        closesocket(client_socket);
        WSACleanup();
        return 1;
    }

    char *request = malloc((size_t)request_length + 1);
    if (request == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        closesocket(client_socket);
        WSACleanup();
        return 1;
    }
    snprintf(request, (size_t)request_length + 1, request_format, request_path, website_to_connect);
    printf("%s", request);
    send(client_socket, request, (size_t)request_length, 0);
    free(request);

    // getting the website response
    size_t capacity = 4096;
    size_t size = 0;
    char *response = malloc(4096);
    if (response == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        closesocket(client_socket);
        WSACleanup();
        return 1;
    }

    while (true) {
        if ((capacity - size) < 4096) {
            capacity = capacity * 2;
            char *temp = realloc(response, capacity);
            if (temp == NULL) {
                fprintf(stderr, "Memory allocation failed.\n");
                closesocket(client_socket);
                WSACleanup();
                return 1;
            } else response = temp;
        }

        int bytes_recieved = recv(client_socket, response + size, 4096, 0);

        if (bytes_recieved > 0) size += bytes_recieved;
        else if (bytes_recieved == 0) break;
        else if (bytes_recieved < 0) {
            fprintf(stderr, "Error in recv function - %d\n", WSAGetLastError());
            closesocket(client_socket);
            WSACleanup();
            return 1;
        }
    }
    response[size] = '\0';
    printf("%s\n", response);
    free(response);
    closesocket(client_socket);
    
    return 0;
}   