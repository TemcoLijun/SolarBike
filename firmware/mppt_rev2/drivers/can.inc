static uint32_t can_mailbox_start;
static unsigned can_tx_error;
static uint32_t can_wait_ms = 100u;

static int can_wait(uintptr_t offset, uint32_t mask, uint32_t expected)
{
    uint32_t start = milliseconds;
    while ((CAN_REG(offset) & mask) != expected) {
        service44();
        if ((uint32_t)(milliseconds - start) >= can_wait_ms) {
            return 0;
        }
    }
    return 1;
}

/* Returns the C0x display code, or zero when the controller is ready. */
static unsigned can_init(void)
{
    /* Hold TXD recessive until the CAN peripheral is configured. */
    REG32(gpio_base(mppt_can_tx) + 0x10u) = BIT(mppt_can_tx.bit);
    gpio_mode(mppt_can_tx, 2u);
    RCC_APB1ENR |= BIT(25);
    (void)RCC_APB1ENR;
    CAN_REG(0x000) = BIT(0); /* MCR: request initialization, exit sleep */
    if (!can_wait(0x004, BIT(0), BIT(0))) {
        return 5;
    }

    /* BTR: normal mode, 8 MHz / (4 * (1 + 12 + 3)) = 125 kbit/s. */
    CAN_REG(0x01c) = (2u << 20) | (11u << 16) | 3u;
    CAN_REG(0x01c) |= 2u << 24; /* SJW 3 tq, retain 125 kbit/s and sample point. */
    CAN_REG(0x200) |= BIT(0);     /* FMR: filter initialization */
    CAN_REG(0x21c) &= ~BIT(0);    /* FA1R: disable bank 0 for configuration */
    CAN_REG(0x204) &= ~BIT(0);    /* FM1R: mask mode */
    CAN_REG(0x20c) |= BIT(0);     /* FS1R: 32-bit filter */
    CAN_REG(0x214) &= ~BIT(0);    /* FFA1R: route to FIFO 0 */
    const uint32_t id = 0x321u << 21;
    CAN_REG(0x240) = id;
    CAN_REG(0x244) = (0x7fdu << 21) | BIT(2) | BIT(1); /* 321 and 323 */
    CAN_REG(0x21c) |= BIT(0);
    CAN_REG(0x200) &= ~BIT(0);

    REG32(gpio_base(mppt_can_rx) + 0x10u) = BIT(mppt_can_rx.bit);
    gpio_mode(mppt_can_rx, 8u); /* Pull RX recessive during transceiver startup. */
    gpio_mode(mppt_can_tx, 10u);
    CAN_REG(0x000) = BIT(6); /* ABOM and hardware retransmission */
    if (can_wait(0x004, BIT(0), 0)) {
        return 0;
    }
    /* bxCAN needs recessive bus bits on RX to synchronize. */
    uint32_t rx = REG32(gpio_base(mppt_can_rx) + 0x08u);
    return (rx & BIT(mppt_can_rx.bit)) ? 7u : 6u;
}

static void can_send(uint32_t id, uint32_t length, uint32_t low, uint32_t high)
{
    can_mailbox_start = milliseconds;
    CAN_REG(0x184) = length;
    CAN_REG(0x188) = low;
    CAN_REG(0x18c) = high;
    CAN_REG(0x180) = (id << 21) | BIT(0);
}

