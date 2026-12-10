#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <winsock2.h>

// array holding the response messages for the response codes
const char *responses[] = {
    "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 6\r\nConnection: close\r\n\r\nHello!", // defualt response for 200 OK
    "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", // response for bad request
    "HTTP/1.1 403 Foridden\r\nContent-Type: text/plain\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", // response for requesting a bad file
    "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", // respoonse for file not found
    "HTTP/1.1 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", // for server errors
    "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: %d\r\nConnection: close\r\n\r\n" // use this if all is ok and build is reqd
};


// helper function to trim the file path function return 0 if the file is accepted and trimmed and 1 if the file is not accepted
// reject absolute paths, and drive letters like C:, reject parent access and hidden files
int trim_file_path(const char *file_path) {
    const char *temp = file_path;
    const char *prev = NULL;
    // check for absolute paths and drive letters, access to parent
    if (temp[0] == '/' || temp[0] == '\\' || temp[1] == ':') return 1;
    if (temp[0] == '.' && temp[1] == '.') return 1;

    // current directory
    if (temp[0] == '.' && temp[1] == '/') {
        
        prev = temp + 1;
        temp += 2; // Move past the './'
        while (*temp != '\0') {
            // if . at start is found, then reject
            if (*prev == '/' && *temp == '.') return 1;
            prev = temp;
            temp++;
        }
    }

    // the file path is accepted 
    return 0;
}


// helper function to read file content and return it as a string
char *read_file_content(const char *file_path) {
    FILE *file = fopen(file_path, "rb");
    if (file == NULL) {
        fprintf(stderr, "Failed to open file - %s\n", file_path);
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0);
    long file_size = ftell(file);
    if (fseek(file, 0, SEEK_SET) != 0);

    char *content = malloc(file_size + 1);
    if (content == NULL) {
        fprintf(stderr, "Memory allocation failed - %s\n", file_path);
        fclose(file);
        return NULL;
    }

    if (fread(content, 1, file_size, file) != file_size) {
        fprintf(stderr, "Failed to read file content - %s\n", file_path);
        free(content);
        fclose(file);
        return NULL;
    }

    content[file_size] = '\0';
    fclose(file);
    return content;
}


// helper function to process the request recieved and build the response string
const char *build_response(const char *req) {
    size_t content_length = 0;
    
    // to extract the file path from the request
    const char *file_start = strpbrk(req, "/");
    file_start++; // Move past the '/'
    const char *file_end = strpbrk(file_start, " ");

    // there is no file path, so we return 200 ok
    if (file_start + 1 == file_end) return responses[0];

    size_t filename_len = file_end - file_start;
    char *file = malloc(filename_len + 1);
    if (file == NULL) return responses[4]; // Return 500 if memory allocation fails
    
    memcpy(file, file_start, filename_len);
    file[filename_len] = '\0';

    // first check if the file is forbidden or not
    if (trim_file_path(file) == 1) {
        // the file is rejected
        free(file);
        return responses[2];
    }
    
    const char *file_content = read_file_content(file);
    if (file_content == NULL) {
        free(file);
        return responses[3]; // Return 404 if file processing fails
    }

    size_t file_content_len = (file_content ? strlen(file_content) : 0);
    content_length += file_content_len;
    int response5_len = snprintf(NULL, 0, responses[5], content_length);

    char *buffer = malloc(response5_len + file_content_len + 1);
    if (buffer == NULL) {
        free(file);
        return responses[4]; // Return 500 if memory allocation fails
    }

    snprintf(buffer, response5_len + 1, responses[5], content_length);
    memcpy(buffer + response5_len, file_content, file_content_len);
    buffer[response5_len + file_content_len] = '\0';
    free(file);
    return buffer;
}


// helper function to check \r\n\r\n
static int contains_header_end(const char *buf, size_t len) {
    if (len < 4) return 0;
    for (size_t i = 0; i + 4 <= len; i++) {
        if (buf[i] == '\r' && buf[i+1] == '\n' && buf[i+2] == '\r' && buf[i+3] == '\n') return 1;
    }
    return 0;
}


int main(int argc, char **argv) {
    int PORT = 28333;
    if (argc == 2) PORT = atoi(argv[1]);
    
    WSADATA wsa;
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
                    // here buffer is the request recieved
                    const char *response = build_response(buffer);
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