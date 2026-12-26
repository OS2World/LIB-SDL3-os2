/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/

/* OS/2 compatibility for SDL_net.
 *
 * getaddrinfo()/getnameinfo() come from libcx (link with -lcx).  The OS/2 TCP/IP stack is
 * IPv4 only: the IPv6 definitions below exist so the shared code compiles.  No IPv6 address
 * is ever returned by the resolver, so those code paths do not run. */
#ifndef SDL_net_os2_h_
#define SDL_net_os2_h_

#include <libcx/net.h>

#ifndef IPPROTO_IPV6
struct in6_addr
{
    unsigned char s6_addr[16];
};

struct sockaddr_in6
{
    unsigned char sin6_len;
    unsigned char sin6_family;
    unsigned short sin6_port;
    unsigned int sin6_flowinfo;
    struct in6_addr sin6_addr;
    unsigned int sin6_scope_id;
};

struct ipv6_mreq
{
    struct in6_addr ipv6mr_multiaddr;
    unsigned int ipv6mr_interface;
};

#define IPPROTO_IPV6        41
#define IPV6_MULTICAST_IF   9
#define IPV6_JOIN_GROUP     12
#define IPV6_V6ONLY         27
#endif

#endif
