static const uint8_t display_pairs[][2] = {
    {6,1}, {2,5}, {2,3}, {2,1}, {1,3}, {1,5}, {5,1}, {1,2},
    {3,6}, {3,5}, {3,2}, {3,1}, {2,4}, {2,6}, {3,4}, {4,3},
    {5,3}, {6,3}, {5,2}, {5,4}, {4,2}, {4,5}, {6,2},
    {6,4}, {6,5},
};

/* Bit order: digit 1 A–G/DP, digit 2 A–G/DP, digit 3 A–G, A, V. */
static volatile uint32_t display_frames[4];
static volatile uint32_t milliseconds;
static volatile uint32_t echo_display;
static volatile uint32_t echo_started;
static int echo_pending;

static uint32_t display_number(uint32_t milliunits, uint32_t unit_segment)
{
    static const uint8_t digits[] = {
        0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f,
    };
    uint32_t value = (milliunits + 5u) / 10u;
    uint32_t point = BIT(7);
    if (value >= 1000u) {
        value = (milliunits + 50u) / 100u;
        point = BIT(15);
    }
    return unit_segment | point | digits[value / 100u] |
           ((uint32_t)digits[(value / 10u) % 10u] << 8) |
           ((uint32_t)digits[value % 10u] << 16);
}

void systick_handler(void)
{
    static unsigned segment;
    static unsigned phase_ms;
    static unsigned frame;
    ++milliseconds;
    if (++phase_ms == 3000u) {
        phase_ms = 0;
        frame = (frame + 1u) % 4u;
    }

    /* Release the previous pair before updating either output latch. */
    static int pair_active;
    if (pair_active) {
        gpio_mode(mppt_j9[display_pairs[segment][0] - 1u], 4u);
        gpio_mode(mppt_j9[display_pairs[segment][1] - 1u], 4u);
        pair_active = 0;
    } else
    for (unsigned i = 0; i < sizeof mppt_j9 / sizeof mppt_j9[0]; ++i) {
        gpio_mode(mppt_j9[i], 4u);
    }
    uint32_t segments = display_frames[frame];
    if (segments == 0u) {
        return; /* Wait for the first ADC readings. */
    }
    do {
        if (++segment == sizeof display_pairs / sizeof display_pairs[0]) {
            segment = 0;
        }
    } while (!(segments & BIT(segment)));

    mppt_pin high = mppt_j9[display_pairs[segment][0] - 1u];
    mppt_pin low = mppt_j9[display_pairs[segment][1] - 1u];
    REG32(gpio_base(high) + 0x10u) = BIT(high.bit) | BIT(low.bit + 16u);
    gpio_mode(low, 2u);
    gpio_mode(high, 2u);
    pair_active = 1;
}

