static inline void display_input(const struct readings *m)
{
    display_frames[0] = display_number(m->pv_millivolts, BIT(24));
    display_frames[1] = display_number(m->pv_milliamps, BIT(23));
}

static inline void display_output(const struct readings *m)
{
    /* 更新显示缓存中的输出电压和电流，随后开始下一个快速控制窗口。 */
    /* R46 is 50 mOhm and U11 has nominal gain 10, giving 0.5 V/A. */
    uint32_t output_milliamps = output_current_ma(m->current_sense_count);
    display_frames[2] = display_number(calibrated_mv(m->bat_millivolts), BIT(24));
    display_frames[3] = display_number(output_milliamps, BIT(23));
}
