#pragma once

#include <stdint.h>

#define PCI_USER_MAX 64

struct pci_user_dev {
    uint16_t vendor;
    uint16_t device;
    uint8_t bus;
    uint8_t slot;
    uint8_t func;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t prog_if;
    uint8_t irq;
    uint8_t _pad[3];
    uint32_t bar0;
};

/* net_only: 0 = all devices, 1 = class 0x02 only
 * returns count, or -1 on error
*/
int pci_list(struct pci_user_dev *out, int max, int net_only);
