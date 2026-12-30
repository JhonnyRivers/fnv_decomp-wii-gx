/* M1: minimal Winsock 1.1 shim. Networking is not used by the Wii port yet. */
#pragma once
#include <stdint.h>
typedef uint16_t u_short;
typedef uint32_t u_long;
typedef uint32_t SOCKET;
#ifndef INVALID_SOCKET
#define INVALID_SOCKET ((SOCKET)~0u)
#endif
#ifndef SOCKET_ERROR
#define SOCKET_ERROR (-1)
#endif
#define AF_INET 2
#define SOCK_STREAM 1
#define SOCK_DGRAM 2
struct sockaddr { uint16_t sa_family; char sa_data[14]; };
