#include "Kernel.h"

#define E1000_VENDOR 0x8086
#define E1000_DEVICE 0x100E

#define REG_CTRL   0x0000
#define REG_STATUS 0x0008
#define REG_EERD   0x0014
#define REG_RAL    0x5400
#define REG_RAH    0x5404

#define CTRL_RST (1u << 26)
#define CTRL_SLU (1u << 6)

static volatile uint32_t *regs;

extern uint64_t termuos_hhdm_base(void);

static inline uint32_t rr(uint32_t off)
{
    return regs[off / 4];
}

static inline void wr(uint32_t off, uint32_t v)
{
    regs[off / 4] = v;
}

static void pci_enable_mmio_master(pci_device_t *dev)
{
    uint32_t cmd = pci_read(dev->bus, dev->slot, dev->func, 0x04);
    cmd |= (1u << 0); /* IO */
    cmd |= (1u << 1); /* Memory */
    cmd |= (1u << 2); /* Bus master */
    pci_write(dev->bus, dev->slot, dev->func, 0x04, cmd);
}

static void delay_loops(void)
{
    for (volatile int i = 0; i < 100000; i++)
        ;
}

int e1000_init(void)
{
    pci_device_t dev;

    if (pci_find(E1000_VENDOR, E1000_DEVICE, &dev) < 0) {
        kprintf("e1000: not found (is -device e1000 on QEMU?)\n");
        return -1;
    }

    kprintf("e1000: pci %u:%u.0 bar0=0x%x irq=%u\n",
            dev.bus, dev.slot, dev.bar[0], dev.irq);

    /* BAR0 must be MMIO (bit0 clear) */
    if (dev.bar[0] & 1) {
        kprintf("e1000: BAR0 is I/O, expected MMIO\n");
        return -1;
    }

    uint64_t phys = (uint64_t)(dev.bar[0] & ~0xFu);
    if (!phys) {
        kprintf("e1000: bad BAR0\n");
        return -1;
    }

    pci_enable_mmio_master(&dev);

    regs = (volatile uint32_t *)(termuos_hhdm_base() + phys);
    kprintf("e1000: mmio=%x\n", (uint32_t)(uintptr_t)regs);

    /* Software reset */
    wr(REG_CTRL, rr(REG_CTRL) | CTRL_RST);
    delay_loops();
    wr(REG_CTRL, rr(REG_CTRL) & ~CTRL_RST);
    wr(REG_CTRL, rr(REG_CTRL) | CTRL_SLU);
    delay_loops();

    kprintf("e1000: status=0x%x\n", rr(REG_STATUS));

    /* MAC from receive address registers */
    uint32_t ral = rr(REG_RAL);
    uint32_t rah = rr(REG_RAH);
    uint8_t mac[6];
    mac[0] = (uint8_t)(ral & 0xff);
    mac[1] = (uint8_t)((ral >> 8) & 0xff);
    mac[2] = (uint8_t)((ral >> 16) & 0xff);
    mac[3] = (uint8_t)((ral >> 24) & 0xff);
    mac[4] = (uint8_t)(rah & 0xff);
    mac[5] = (uint8_t)((rah >> 8) & 0xff);

    kprintf("e1000: mac %x:%x:%x:%x:%x:%x\n",
            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    kprintf("e1000: phase 1 ok\n");
    return 0;
}

static int e1000_driver_init(void)
{
    return e1000_init();
}

void e1000_register(void)
{
    static const driver_t d = {
        .name = "e1000",
        .init = e1000_driver_init,
        .priority = 45,
    };
    driver_register(&d);
}
