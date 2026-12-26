/* gp: feed the virtual game port for joystick tests.  gp ax ay bx by switch [ms]  (no args: dump GAME$) */
#define INCL_DOS
#define INCL_DOSDEVIOCTL
#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HFILE open1(const char *name, ULONG mode)
{
    HFILE h = 0; ULONG act;
    APIRET rc = DosOpen((PSZ)name, &h, &act, 0, FILE_NORMAL, OPEN_ACTION_OPEN_IF_EXISTS, mode | OPEN_SHARE_DENYNONE, NULL);
    if (rc) { printf("open %s rc=%lu\n", name, rc); exit(1); }
    return h;
}
static void ioc(HFILE h, ULONG fn, const char *tag, ULONG size)
{
    static unsigned char buf[64]; ULONG len = size, i; APIRET rc;
    memset(buf, 0, sizeof(buf));
    rc = DosDevIOCtl(h, 0x80, fn, NULL, 0, NULL, buf, size, &len);
    printf("%s rc=%lu len=%lu:", tag, rc, len);
    for (i = 0; i + 1 < len; i += 2) printf(" %d", *(short *)(buf + i));
    printf("\n");
}
int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc >= 6) {
        unsigned char pkt[10] = {0};
        ULONG done; int i, ms = argc > 6 ? atoi(argv[6]) : 0;
        HFILE pad = open1("GAMEPAD$", OPEN_ACCESS_READWRITE);
        for (i = 0; i < 4; i++) pkt[i * 2] = (unsigned char)atoi(argv[1 + i]);
        pkt[8] = (unsigned char)strtoul(argv[5], NULL, 0);
        printf("write rc=%lu\n", DosWrite(pad, pkt, sizeof(pkt), &done));
        if (ms) DosSleep(ms);
        DosClose(pad);
    }
    {
        HFILE g = open1("GAME$", OPEN_ACCESS_READONLY);
        ioc(g, 0x01, "version", 4);
        ioc(g, 0x02, "parms", 16);
        ioc(g, 0x04, "calib", 24);
        {
            unsigned char mask = 0x0F, port[22]; ULONG plen = 1, dlen; int i; APIRET rc;
            rc = DosDevIOCtl(g, 0x80, 0x60, &mask, 1, &plen, NULL, 0, NULL);
            printf("reset rc=%lu\n", rc);
            for (i = 0; i < 3; i++) {
                memset(port, 0, sizeof(port)); dlen = sizeof(port);
                rc = DosDevIOCtl(g, 0x80, 0x20, NULL, 0, NULL, port, sizeof(port), &dlen);
                printf("port rc=%lu len=%lu mask=0x%x buttons=0x%x ticks=%lu\n", rc, dlen, port[16], port[17], *(ULONG *)(port + 18));
                DosSleep(100);
            }
        }
        ioc(g, 0x10, "status", 18);
        DosClose(g);
    }
    return 0;
}
