# Learning Networking
A small Windows C project for learning the basics of TCP sockets and HTTP.

## Build

The source uses the Windows Winsock API. On Windows, you can build it with a C compiler such as MinGW-w64 GCC. From the repository root in PowerShell:

```powershell
gcc .\client\webClient.c -o .\client\webClient.exe -lws2_32
gcc .\server\webServer.c -o .\server\webServer.exe -lws2_32
```

Install MinGW-w64 and make sure `gcc` is on your `PATH`. The `-lws2_32` option links the Winsock library.

## Run

Start the server in one terminal, server starts at port number 28333 by default.
```powershell
.\server\webServer.exe <port_number (optional)>
```

In another terminal, connect to the local server:

```powershell
.\client\webClient.exe http://localhost:28333 
```

You can also point the client at another HTTP server:

```powershell
.\client\webClient.exe http://example.com
```

Writing `http://` is not compulsory.
```powershell
.\client\webClient.exe localhost:28333
```
```powershell
.\client\webClient.exe example.com
```
The client requests the root path (`/`) using plain HTTP. HTTPS URLs are not supported yet.

For Explanation of each file refer `README_client.md` for client and `README_server.md` for server.