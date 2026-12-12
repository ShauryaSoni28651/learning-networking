# NIST Time Checker
 
A small Windows console program that gets the current time from a NIST time server and prints it next to your computer's clock, so you can compare the two.
 
## How it works
 
1. Connects over TCP to `time.nist.gov` on port 37 (the Time protocol, RFC 868).
2. Reads 4 bytes from the server. These are a 32-bit big-endian count of seconds since 1900-01-01 00:00:00 UTC.
3. Gets the local time with `time()`, which counts seconds since 1970-01-01 UTC, and adds 2208988800 to convert it to the 1900 epoch.
4. Prints both values so they can be compared.
 
## Requirements
 
- Windows (uses Winsock2)
- A C compiler such as MinGW-w64 (GCC) or MSVC
- Internet access
 
## Build
 
```
gcc client.c -o cleint.exe -lws2_32
```
 
## Run
 
```
client.exe
```
 
Example output:
 
```
Time received: 4006043301 seconds since 1900-01-01 00:00:00 UTC
Current time: 4006043300 seconds since 1900-01-01 00:00:00 UTC
```

## Legality and Allowable Use
 
NIST runs this server for public use, so the general public is welcome to query it. Connecting to servers whose owners don't want you to can be against the law, but that isn't the case here.
 
The NIST server should never be queried more than once every four seconds. Exceeding this rate may cause NIST to refuse service.
 
If you run the program repeatedly, wait at least 4 seconds between runs. On the command line:
 
```
sleep 4; ./nist_time.exe
```
 
On Windows PowerShell, use:
 
```
Start-Sleep -Seconds 4; .\nist_time.exe
```
 
 
## Notes
 
- Port 37 is the raw Time protocol. Some networks and firewalls block it.
- The 1900-to-1970 offset is 2208988800 seconds (70 years, including 17 leap days).
 