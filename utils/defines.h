#ifndef _DEFINES_H_
#define _DEFINES_H_

#include <cstdint>

using uint8_t = std::uint8_t;
using uint16_t = std::uint16_t;
using uint32_t = std::uint32_t;
using uint64_t = std::uint64_t;

#define ADDR_FAMILY_V4 0
#define ADDR_FAMILY_V6 1

#define SOCKET_PORT 8888
/**
 * It's hard to "punch the hole" in NAT by TCP connections.
 * Problem in the connection state, so we use UDP protocol
 */
#define SOCKET_UDP_TYPE 0
#define SOCKET_TCP_TYPE 1
#define SOCKET_PROTO SOCKET_UDP_TYPE
#define SOCKET_MAX_CONNECTIONS 2000
#define SOCKET_ADDR_FAMILY ADDR_FAMILY_V4

#define SERVER_SOCKET_ADDR 0
#define SERVER_PUBLIC_ADDR SERVER_SOCKET_ADDR

#define MESSAGE_MAX_SIZE 1024

#define MAX_IDLE_WAITINGS 10

#define CLIENT_DEFAULT_GROUP_ID 27

#define INVALID_GROUP_ID_VALUE 0xFFFFFFFF
#define PENDING_GROUP_ID_VALUE 0xFFFFFFFE
#define SERVER_CONN_GROUP_ID_VALUE 0xFFFFFFFD

#endif
