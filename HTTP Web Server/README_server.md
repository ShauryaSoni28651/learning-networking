# Explanation

## Main contents

```c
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
```
This create a TCP socket for IPv4 connections. If creation fails, socket returns `INVALID_SOCKET` and `WSAGetLastError()` provides the Winsock error code.
The struct is filled with IPv4 addresses, `sin_port` sets the listening port and `htons` converts it to network byte order. `sin_addr.s_addr` uses `INADDR_ANY` so the server can accept connections sent to any of the computer’s network interfaces. `htonl` converts the address to network byte order.


```c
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
```
`bind()` assigns the socket to the address and port configured in the server's address. `listen()` makes the bound socket as a listening socket, and make it ready to accept incoming TCP connection requests. `SOMAXCONN` asks Winsock to use its maximum reasonable queue size for pending connections, and sets it to that.


```c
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
```
The outer `while (1)` loop keeps the server running so it can handle client one at a time. `accept()` waits for a client to connect and returns a new socket for communicating with that client. The listening socket, `server_socket`, stays open for future connections. Passing `NULL` for the address arguments means that the server does not collect client's addreess information.
For each client, the server allocates a 4096-byte buffer to store the incoming request. It uses capacity to track allocated space and size to track how many bytes have arrived. When fewer than 4096 bytes remain, the code doubles the buffer with realloc. `buffer + size` points to the unused part of the buffer, so each call to `recv()` appends the next chunk.
When `recv()` returns a positive number, that many bytes are added to size. The server then calls `contains_header_end()` to look for `\r\n\r\n`, the marker at the end of the HTTP headers. When it finds the marker, the receive loop ends so the server can continue processing the request.
If `recv()` returns 0, the client has closed the connection. If it returns a negative value, an error occurred and the code prints the Winsock error. After the receive loop, the code null-terminates `'\0'` and frees the request buffer to avoid memory leaks, then closes the client socket. The outer loop can then accept another client.


## Helper functions

```c
static int contains_header_end(const char *buf, size_t len) {
    if (len < 4) return 0;
    for (size_t i = 0; i + 4 <= len; i++) {
        if (buf[i] == '\r' && buf[i+1] == '\n' && buf[i+2] == '\r' && buf[i+3] == '\n')
            return 1;
    }
    return 0;
}
```
This helper function check for `\r\n\r\n` pattern in the give buffer, and return `TRUE` if found, else it returns `FALSE`.
