#include <SDL3_net/SDL_net.h>
#include "common.h"

int main(void)
{
    NET_Address *lo, *host, **local;
    NET_Server *server;
    NET_StreamSocket *client, *peer = NULL;
    NET_DatagramSocket *u1, *u2;
    NET_Datagram *dg = NULL;
    char buf[32];
    int i, got = 0, n = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    CHECK(NET_Init(), "NET_Init");
    printf("SDL_net %d\n", NET_Version());

    lo = NET_ResolveHostname("127.0.0.1");
    CHECK(lo && NET_WaitUntilResolved(lo, 5000) == NET_SUCCESS, "resolve 127.0.0.1 -> %s", lo ? NET_GetAddressString(lo) : "?");
    host = NET_ResolveHostname("localhost");
    CHECK(host && NET_WaitUntilResolved(host, 5000) == NET_SUCCESS, "resolve localhost -> %s",
          host && NET_GetAddressString(host) ? NET_GetAddressString(host) : "?");
    local = NET_GetLocalAddresses(&n);
    CHECK(local && n > 0, "local addresses: %d", n);
    for (i = 0; i < n; i++) printf("       %s\n", NET_GetAddressString(local[i]));
    NET_FreeLocalAddresses(local);
    if (!lo) return RESULT();

    server = NET_CreateServer(lo, 47123, 0);
    CHECK(server != NULL, "TCP server");
    client = NET_CreateClient(lo, 47123, 0);
    CHECK(client && NET_WaitUntilConnected(client, 5000) == NET_SUCCESS, "TCP connect");
    for (i = 0; server && i < 100 && !peer; i++) { NET_AcceptClient(server, &peer); SDL_Delay(20); }
    CHECK(peer != NULL, "TCP accept");
    if (client && peer) {
        CHECK(NET_WriteToStreamSocket(client, "ping", 5), "TCP write");
        SDL_zeroa(buf);
        for (i = 0; i < 100 && got < 5; i++) {
            int r = NET_ReadFromStreamSocket(peer, buf + got, (int)sizeof(buf) - got);
            if (r < 0) break;
            got += r;
            SDL_Delay(20);
        }
        CHECK(got == 5 && !SDL_strcmp(buf, "ping"), "TCP read %d bytes '%s'", got, buf);
    }
    NET_DestroyStreamSocket(peer);
    NET_DestroyStreamSocket(client);
    NET_DestroyServer(server);

    u1 = NET_CreateDatagramSocket(lo, 47124, 0);
    u2 = NET_CreateDatagramSocket(lo, 47125, 0);
    CHECK(u1 && u2, "UDP sockets");
    if (u1 && u2) {
        CHECK(NET_SendDatagram(u1, lo, 47125, "udp!", 5), "UDP send");
        for (i = 0; i < 100 && !dg; i++) { NET_ReceiveDatagram(u2, &dg); SDL_Delay(20); }
        CHECK(dg && dg->buflen == 5 && !SDL_strcmp((char *)dg->buf, "udp!") && dg->port == 47124, "UDP receive");
        NET_DestroyDatagram(dg);
    }
    NET_DestroyDatagramSocket(u1);
    NET_DestroyDatagramSocket(u2);
    NET_UnrefAddress(lo);
    NET_UnrefAddress(host);
    NET_Quit();
    return RESULT();
}
