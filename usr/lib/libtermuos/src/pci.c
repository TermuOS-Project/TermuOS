#include "pci.h"
#include <syscall.h>

int pci_list(struct pci_user_dev *out, int max, int net_only)
{
    long n;

    if (!out || max <= 0)
        return -1;
    if (max > PCI_USER_MAX)
        max = PCI_USER_MAX;
    
    n = __syscall3(SYS_PCI_LIST, (long)out, (long)max, (long)net_only);
    return (int)n;
}
