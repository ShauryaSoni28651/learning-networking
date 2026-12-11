# Explanation

## Main contents

```c
WSADATA wsa;
if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    fprintf(stderr, "WSAStartup failed.\n");
    return 1
}
```
`WSADATA` is a Windows structure that holds information about the Winsock implementation. You pass it to WSAStartup when starting Winsock, and it gives a result of 0 when it suceeds.
WSAStartup initializes the socket library and fills data with details such as the Winsock version available. `MAKEWORD` is responsible for calling the version specified. For example, `MAKEWORD(2, 2)` calls for Winsock version 2.2.


```c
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
```
`hints` tell the getaddrinfo what kinds of addresses the program wants. `AF_INET` request for a IPv4 address. `AF_UNSPEC` to allow both kind of addresses. `SOCK_STREAM` requests a stream socket used by TCP. `IPPROTO_TCP` specifiec TCP as the protocol being used.
`getaddrinfo` function gives a linked list of addresses to connect to the `results` struct pointing to the first address.


```c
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
```
The loop is to traverse through the linked list and try to make connection, if the connection suceeds, then the loop breaks, else continues till the connection suceeds, or until it reacehs the end of the linked list.


```c
int len = snprintf(NULL, 0, "GET / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", website_to_connect) + 1;
char *request = malloc(len);
if (request == NULL) {
    fprintf(stderr, "Memory allocation failed.\n");
    closesocket(client_socket);
    WSACleanup();
    return 1;
}

snprintf(request, len, "GET / HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", website_to_connect);
send(client_socket, request, strlen(request), 0);
```
Asking the length of the build string using `snprintf` then using that length to allocate memory accordingly and transffering the fromat string to request and sending.


```c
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
```
This code reads data from `client_socket` until the server closes the connection. It stores the recieved bytes in a dynamically growing buffer, then prints them as a string. `capacity` is the smount of memory allocated. `size` is the number of bytes recieved. `response` store the response as a string.
Before each call to `recv`, the code checks whether there is room for another 4096 bytes. If not, it doubles the buffer with realloc. `response + size` points to the first unused position in the buffer. Finally a null terminator `'\0'` is added to make it a valid string, for `printf` to print to the console. Then frees the response buffer, to avoid memory leak and closes the socket.


## Helper functions

```c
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
```
This function compares the full url and extracts the hostname from it, rejects the `http://` if found by moving the start pointer by 7(length of `http://`). The function `strpbrk` finds the first `: or /` and return the pointer to `temp_url_end`. If the `strpbrk` finds `:` then the port number is also calculated and set.

The program only skips the `http://` part and not `https://`. It also assumes the URL'S pornt numerb is valid.