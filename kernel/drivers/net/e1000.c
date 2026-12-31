#include "Kernel.h"

#define E1000_VENDOR 0x8086
#define E1000_DEVICE 0x100E

#define REG_CTRL   0x0000
#define REG_STATUS 0x0008
#define REG_EERD   0x0014
#define REG_RAL    0x5400
#define REG_RAH    0x5404
#define REG_TDBAL  0x3800
#define REG_TDBAH  0x3804
#define REG_TDLEN  0x3808
#define REG_TDH    0x3810
#define REG_TDT    0x3818
#define REG_TCTL   0x0400
#define REG_TIPG   0x0410

#define TCTL_EN   (1u << 1)
#define TCTL_PSP  (1u << 3)
#define TCTL_CT_SHIFT   4
#define TCTL_COLD_SHIFT 12

#define CMD_EOP  (1u << 0)
#define CMD_IFCS (1u << 1)
#define CMD_RS   (1u << 3)
#define STA_DD   (1u << 0)

#define E1000_TX_COUNT 8

#define CTRL_RST (1u << 26)
#define CTRL_SLU (1u << 6)

struct e1000_tx_desc {
    uint64_t addr;
    uint16_t length;
    uint8_t  cso;
    uint8_t  cmd;
    uint8_t  status;
    uint8_t  css;
    uint16_t special;
} __attribute__((packed));

static struct e1000_tx_desc tx_ring[E1000_TX_COUNT];
__attribute__((aligned(16)));
static uint8_t tx_buf[E1000_TX_COUNT][2048]
__attribute__((aligned(16)));
static uint16_t tx_tail;

extern uint64_t kvirt_to_phys(void *virt);

#define REG_RDBAL 0x2800
#define REG_RDBAH 0x2804
#define REG_RDLEN 0x2808
#define REG_RDH   0x2810
#define REG_RDT   0x2818
#define REG_RCTL  0x0100
#define REG_IMC   0x00D8
#define REG_IMS   0x00D0

#define RCTL_EN      (1u << 1)
#define RCTL_SBP     (1u << 2)
#define RCTL_UPE     (1u << 3)
#define RCTL_MPE     (1u << 4)
#define RCTL_LPE     (1u << 5)
#define RCTL_LBM_NONE (0u << 6)
#define RCTL_BAM     (1u << 15)
#define RCTL_BSIZE_2048 (0u << 16)
#define RCTL_SECRC   (1u << 26)

#define E1000_RX_COUNT 16
#define E1000_RX_BUF   2048

struct e1000_rx_desc {
    uint64_t addr;
    uint16_t length;
    uint16_t csum;
    uint8_t  status;
    uint8_t  errors;
    uint16_t special;
} __attribute__((packed));

static struct e1000_rx_desc rx_ring[E1000_RX_COUNT] __attribute__((aligned(16)));
static uint8_t rx_buf[E1000_RX_COUNT][E1000_RX_BUF] __attribute__((aligned(16)));
static uint16_t rx_next;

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

static int e1000_tx_init(void)
{
    for (int i = 0; i < E1000_TX_COUNT; i++) {
        tx_ring[i].addr = 0;
        tx_ring[i].length = 0;
        tx_ring[i].cso = 0;
        tx_ring[i].cmd = 0;
        tx_ring[i].status = 0;
        tx_ring[i].css = 0;
        tx_ring[i].special = 0;
    }

    uint64_t phys = kvirt_to_phys(tx_ring);
    if (phys & 0xf) {
        kprintf("e1000: tx_ring not aligned\n");
        return -1;
    }

    wr(REG_TDBAL, (uint32_t)(phys & 0xffffffffu));
    wr(REG_TDBAH, (uint32_t)(phys >> 32));
    wr(REG_TDLEN, (uint32_t)(E1000_TX_COUNT * sizeof(struct e1000_tx_desc)));
    wr(REG_TDH, 0);
    wr(REG_TDT, 0);
    tx_tail = 0;

    /* TIPG: standard values used by many hobby drivers */
    wr(REG_TIPG, (6 << 20) | (8 << 10) | 10);

    uint32_t tctl = TCTL_EN | TCTL_PSP |
                    (0x10u << TCTL_CT_SHIFT) |
                    (0x40u << TCTL_COLD_SHIFT);
    wr(REG_TCTL, tctl);

    kprintf("e1000: tx ring phys=0x%x len=%u\n",
            (uint32_t)phys, (unsigned)(E1000_TX_COUNT * sizeof(struct e1000_tx_desc)));
    return 0;
}

static int e1000_rx_init(void)
{
    for (int i = 0; i < E1000_RX_COUNT; i++) {
        rx_ring[i].addr = kvirt_to_phys(rx_buf[i]);
        rx_ring[i].length = 0;
        rx_ring[i].csum = 0;
        rx_ring[i].status = 0;
        rx_ring[i].errors = 0;
        rx_ring[i].special = 0;
    }

    uint64_t phys = kvirt_to_phys(rx_ring);
    wr(REG_RDBAL, (uint32_t)(phys & 0xffffffffu));
    wr(REG_RDBAH, (uint32_t)(phys >> 32));
    wr(REG_RDLEN, (uint32_t)(E1000_RX_COUNT * sizeof(struct e1000_rx_desc)));
    wr(REG_RDH, 0);
    wr(REG_RDT, E1000_RX_COUNT - 1);
    rx_next = 0;

    wr(REG_IMC, 0xffffffffu);

    uint32_t rctl = RCTL_EN | RCTL_BAM | RCTL_SECRC |
                    RCTL_BSIZE_2048 | RCTL_UPE | RCTL_MPE;
    wr(REG_RCTL, rctl);

    kprintf("e1000: rx ring phys=0x%x\n", (uint32_t)phys);
    return 0;
}

static int e1000_send_raw(const void *data, uint32_t len)
{
    if (!regs || !data || len == 0 || len > 1518)
        return -1;

    uint16_t i = tx_tail;
    struct e1000_tx_desc *d = &tx_ring[i];

    /* wait for previous use of this slot (DD) or first use */
    for (volatile int t = 0; t < 1000000; t++) {
        if (d->status & STA_DD || d->cmd == 0)
            break;
    }

    uint8_t *dst = tx_buf[i];
    const uint8_t *src = (const uint8_t *)data;
    for (uint32_t n = 0; n < len; n++)
        dst[n] = src[n];

    d->addr = kvirt_to_phys(dst);
    d->length = (uint16_t)len;
    d->cso = 0;
    d->cmd = CMD_EOP | CMD_IFCS | CMD_RS;
    d->status = 0;
    d->css = 0;
    d->special = 0;

    __asm__ volatile("" ::: "memory");

    tx_tail = (uint16_t)((i + 1) % E1000_TX_COUNT);
    wr(REG_TDT, tx_tail);

    return 0;
}

void e1000_poll(void)
{
    if (!regs)
        return;

    while (rx_ring[rx_next].status & STA_DD) {
        struct e1000_rx_desc *d = &rx_ring[rx_next];
        uint16_t len = d->length;

        if (len >= 14 && !(d->errors))
            net_receive(rx_buf[rx_next], len);

        d->status = 0;
        __asm__ volatile("" ::: "memory");

        /* hand descriptor back to HW */
        wr(REG_RDT, rx_next);

        rx_next = (uint16_t)((rx_next + 1) % E1000_RX_COUNT);
    }
}

static void e1000_send_cb(const void *data, size_t len)
{
    (void)e1000_send_raw(data, (uint32_t)len);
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
        (unsigned)mac[0], (unsigned)mac[1], (unsigned)mac[2],
        (unsigned)mac[3], (unsigned)mac[4], (unsigned)mac[5]);
    kprintf("e1000: phase1 ok\n");

    if (e1000_tx_init() < 0)
        return -1;
    kprintf("e1000: phase2 tx ok\n");

    if (e1000_rx_init() < 0)
        return -1;
    kprintf("e1000: phase3 rx ok\n");

        for (int i = 0; i < 6; i++)
        netif.mac.b[i] = mac[i];

    netif.ip.b[0] = 10;
    netif.ip.b[1] = 0;
    netif.ip.b[2] = 2;
    netif.ip.b[3] = 15;
    netif.gateway.b[0] = 10;
    netif.gateway.b[1] = 0;
    netif.gateway.b[2] = 2;
    netif.gateway.b[3] = 2;
    netif.netmask.b[0] = 255;
    netif.netmask.b[1] = 255;
    netif.netmask.b[2] = 255;
    netif.netmask.b[3] = 0;

    netif.send = e1000_send_cb; /* see below */
    net_init();
    kprintf("e1000: netif up\n");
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
