static void can_poll(void)
{
    static uint32_t last_heartbeat;
    uint32_t status = CAN_REG(0x008);
    if (status & BIT(0)) {
        if (status & BIT(1)) {
            can_last_ack_ms = milliseconds;
            if (echo_pending) {
                echo_display = 0x4fu | (0x5bu << 8) | (0x5bu << 16); /* 322 */
            }
            can_ack_seen = 1;
            can_tx_error = 0u;
        } else {
            can_tx_error = ((CAN_REG(0x018) >> 4) & 7u) == 3u ? 2u : 3u;
        }
        echo_pending = 0;
        CAN_REG(0x008) = BIT(0); /* Clear mailbox completion. */
    }
    if (!(status & BIT(26))) { /* Mailbox 0 must be empty. */
        /* A blocked transmitter must not hide a received test frame. */
        if ((CAN_REG(0x00c) & 3u) && (CAN_REG(0x1b0) >> 21) == 0x321u) {
            echo_started = milliseconds;
            echo_display = 0x4fu | (0x5bu << 8) | (0x06u << 16);
        }
        return;
    }
    uint32_t now = milliseconds;
    if ((uint32_t)(now - last_heartbeat) >= 1000u) {
        last_heartbeat = now;
        can_send(0x123u, 4u, 0x44332211u, 0u);
    } else if (CAN_REG(0x00c) & 3u) {
        uint32_t rx_id = CAN_REG(0x1b0) >> 21;
        uint32_t length = CAN_REG(0x1b4) & 15u;
        uint32_t low = CAN_REG(0x1b8);
        uint32_t high = CAN_REG(0x1bc);
        CAN_REG(0x00c) = BIT(5); /* Release FIFO 0 entry. */
        if (rx_id == 0x323u) {
            return;
        }
        echo_started = now;
        echo_display = 0x4fu | (0x5bu << 8) | (0x06u << 16); /* 321 */
        echo_pending = 1;
        can_send(0x322u, length > 8u ? 8u : length, low, high);
#ifdef CONTROL57
    } else if (policy_pending&1u) {
        can_send(0x14cu,8u,policy_can[0],policy_can[1]);
        policy_pending&=~1u;
    } else if (policy_pending&2u) {
        can_send(0x14du,8u,policy_can[2],policy_can[3]);
        policy_pending&=~2u;
#ifdef BENCH65
    } else if (policy_pending&8u) {
        can_send(0x14fu,8u,exit65[0],exit65[1]);
        policy_pending&=~8u;
#endif
#ifdef BENCH68
    } else if (policy_pending&16u) {
        can_send(0x14eu,8u,report68[0],report68[1]);
        policy_pending&=~16u;
#endif
#ifdef BENCH59
    } else if (policy_pending&4u) {
        can_send(0x14eu,8u,report59[0],report59[1]);
        policy_pending&=~4u;
#endif
#endif
    } else if (bench_can_pending & BIT(0)) {
        can_send(0x124u, 8u, bench_can_voltage[0], bench_can_voltage[1]);
        bench_can_pending &= ~BIT(0);
    } else if (bench_can_pending & BIT(1)) {
        can_send(0x125u, 8u, bench_can_status[0], bench_can_status[1]);
        bench_can_pending &= ~BIT(1);
    } else if (bench_can_pending & BIT(2)) {
        can_send(0x126u, 8u, bench_can_thermistors[0], bench_can_thermistors[1]);
        bench_can_pending &= ~BIT(2);
    } else if (bench_can_pending & BIT(3)) {
        can_send(0x127u, 8u, bench_can_protection[0], bench_can_protection[1]);
        bench_can_pending &= ~BIT(3);
    } else if (bench_can_pending & BIT(4)) {
        can_send(0x128u, 6u, bench_can_temperature[0], bench_can_temperature[1]);
        bench_can_pending &= ~BIT(4);
    } else if (bench_can_pending & BIT(5)) {
        can_send(0x129u, 4u, boost_report, 0u);
        bench_can_pending &= ~BIT(5);
    } else if (bench_can_pending & BIT(6)) {
        can_send(0x12au, 8u, timing_report[0], timing_report[1]);
        bench_can_pending &= ~BIT(6);
    } else if (bench_can_pending & BIT(7)) {
        can_send(0x12fu, 8u, link_report[0], link_report[1]);
        bench_can_pending &= ~BIT(7);
    } else if (bench_can_pending & BIT(8)) {
        can_send(0x132u, 8u, limit_report[0], limit_report[1]);
        bench_can_pending &= ~BIT(8);
    } else if (bench_can_pending & BIT(9)) {
        can_send(0x133u, 4u, range_report, 0u);
        bench_can_pending &= ~BIT(9);
    } else if (bench_can_pending & BIT(10)) {
        can_send(0x134u, 8u, repeat_report, held_samples);
        bench_can_pending &= ~BIT(10);
    } else if (bench_can_pending & BIT(11)) {
        can_send(0x135u, 8u, cv_report[0], cv_report[1]);
        bench_can_pending &= ~BIT(11);
    } else if (bench_can_pending & BIT(12)) {
        can_send(0x137u, 8u, cv_status, L2_ISAT_CONFIG_MA | (RISE_BUDGET_MA << 16));
        bench_can_pending &= ~BIT(12);
    } else if (bench_can_pending & BIT(13)) {
        can_send(0x138u, 8u, cal_report[0], cal_report[1]);
        bench_can_pending &= ~BIT(13);
    } else if (bench_can_pending & BIT(15)) {
        can_send(0x13bu, 8u, pulse33[0], pulse33[1]);
        bench_can_pending &= ~BIT(15);
    } else if (bench_can_pending & BIT(16)) {
        can_send(0x13cu, 8u, report35, slots35);
        bench_can_pending &= ~BIT(16);
    } else if (bench_can_pending & BIT(17)) {
        can_send(0x13du, 8u, diag36[0], diag36[1]);
        bench_can_pending &= ~BIT(17);
    } else if (bench_can_pending & BIT(18)) {
        can_send(0x13eu, 8u, diag37[0], diag37[1]);
        bench_can_pending &= ~BIT(18);
    } else if (bench_can_pending & BIT(19)) {
        can_send(0x13fu, 8u, diag38[0], diag38[1]);
        bench_can_pending &= ~BIT(19);
    } else if (bench_can_pending & BIT(20)) {
        can_send(0x140u,8u,diag39[0],diag39[1]);
        bench_can_pending &= ~BIT(20);
    } else if (bench_can_pending & BIT(21)) {
        can_send(0x141u,8u,diag42[0],diag42[1]);
        bench_can_pending &= ~BIT(21);
    } else if (bench_can_pending & BIT(22)) {
        can_send(0x142u,8u,u4guard.code | (u4guard.overlap<<8) |
            (u4guard.pv<<16), (u4guard.bat&65535u) | (u4guard.raw<<16));
        bench_can_pending &= ~BIT(22);
    } else if (bench_can_pending & BIT(23)) {
        can_send(0x143u,8u,(load.start_mv&65535u) | (load.end_mv<<16),
            load.votes | (load.result<<8) | (load.samples<<16) | (load.state<<24));
        bench_can_pending &= ~BIT(23);
    } else if (bench_can_pending & BIT(24)) {
        can_send(0x144u,8u,pv48.ma | (pv48.state<<16) | (pv48.cap<<24),pv48.power);
        bench_can_pending &= ~BIT(24);
    } else if (bench_can_pending & BIT(25)) {
        can_send(0x145u,8u,pv48.floor | (pv48.ceiling<<16) | ((pv48.dir>0)<<24),
                 diag42[0]);
        bench_can_pending &= ~BIT(25);
    } else if (bench_can_pending & BIT(26)) {
        can_send(0x146u,8u,snap50[0],snap50[1]);
        bench_can_pending &= ~BIT(26);
    } else if (bench_can_pending & BIT(27)) {
        can_send(0x147u,8u,status52[0],status52[1]);
        bench_can_pending &= ~BIT(27);
    } else if (bench_can_pending & BIT(28)) {
        can_send(0x148u,8u,power52[0],power52[1]);
        bench_can_pending &= ~BIT(28);
    } else if (bench_can_pending & BIT(29)) {
        can_send(0x149u,8u,raw52[0]|(raw52[1]<<16),raw52[2]|(raw52[3]<<16));
        bench_can_pending &= ~BIT(29);
#ifdef BENCH55
    } else if (bench_can_pending & BIT(30)) {
        can_send(0x14au,8u,handoff55[0],handoff55[1]);
        bench_can_pending &= ~BIT(30);
#ifdef BENCH56
    } else if (bench_can_pending & BIT(31)) {
        can_send(0x14bu,8u,stats56[0],stats56[1]);
        bench_can_pending &= ~BIT(31);
#endif
#endif
    } else if (bench_can_pending & BIT(14)) {
        can_send(0x139u, 8u, feedback_report[0], feedback_report[1]);
        bench_can_pending &= ~BIT(14);
    }
}

