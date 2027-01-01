#include <stdio.h>
#include <string.h>
#include <pci.h>

static void put_hex2(unsigned v)
{
    const char *h = "0123456789abcdef";
    char b[3];
    b[0] = h[(v >> 4) & 0xf];
    b[1] = h[v & 0xf];
    b[2] = 0;
    printf("%s", b);
}

static void put_hex4(unsigned v)
{
    put_hex2((v >> 8) & 0xff);
    put_hex2(v & 0xff);
}

static void put_hex8(unsigned v)
{
    put_hex2((v >> 24) & 0xff);
    put_hex2((v >> 16) & 0xff);
    put_hex2((v >> 8) & 0xff);
    put_hex2(v & 0xff);
}

static int is_lsnet(const char *argv0)
{
    const char *p = argv0 ? argv0 : "";
    while (*p)
        p++;
    while (p > argv0 && p[-1] != '/')
        p--;
    return strncmp(p, "lsnet", 5) == 0;
}

int main(int argc, char **argv)
{
    struct pci_user_dev list[PCI_USER_MAX];
    int net_only = 0;
    int n, i;

    if (argc >= 1 && is_lsnet(argv[0]))
        net_only = 1;
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] == 'n')
            net_only = 1;
    }

    n = pci_list(list, PCI_USER_MAX, net_only);
    if (n < 0) {
        printf("pci: list failed\n");
        return 1;
    }

    printf("BDF      VEN:DEV   CLASS  IRQ  BAR0\n");

    for (i = 0; i < n; i++) {
        put_hex2(list[i].bus);
        printf(":");
        put_hex2(list[i].slot);
        printf(".");
        put_hex2(list[i].func);
        printf("  ");
        put_hex4(list[i].vendor);
        printf(":");
        put_hex4(list[i].device);
        printf("   ");
        put_hex2(list[i].class_code);
        put_hex2(list[i].subclass);
        put_hex2(list[i].prog_if);
        printf("  ");
        printf("%d", (int)list[i].irq);
        printf("  ");
        put_hex8(list[i].bar0);
        if (list[i].class_code == 0x02)
            printf(" net");
        printf("\n");
    }

    printf("%d device(s)\n", n);
    return 0;
}
