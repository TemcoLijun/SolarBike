/* Host-only. Each sequence starts in continuous mode after load qualification. */
static void begin_trace(void)
{
    load=(struct load38){.state=DRIVE38};
    u4guard=(struct guard45){0};
    start56=(struct transition56){0};
    protection_flags=1;
    current_zero=10;
    fault37=trip42=cv_overvoltage=0;
    live42=pwm_mode42=1;
    thermal39=current39=1000;
    pv48.block=0;
    reset42();
}
static void sample(unsigned now,unsigned pv,unsigned bat,unsigned raw,unsigned trip)
{
    pv_code=(pv*4095u+41250u)/82500u;
    ADC_DR=(bat*4095u+41250u)/82500u;
    ADC_SR=2;
    ADC2_REG(0)=2;
    ADC2_REG(0x4c)=raw;
    trip42=trip;
    int result=step(now,0);
    printf("%d %u %u %u %u %u %u %u %u %u %u\n",result,u4guard.code,
        loop42.demand>>8,loop42.reason,live42,pwm_mode42,cv_overvoltage,
        u4guard.falling,protection_flags,load.state,MASTER37(0x38));
}
#ifdef CHECK_WINDOW
#include <assert.h>
static void check_window(void)
{
    struct runtime r = {.zero_min=4095, .startup_complete=1};
    struct readings m = {.pv_millivolts=23000};
    for(unsigned i=0;i<5;i++){
        ADC2_REG(0)=2;
        ADC2_REG(0x4c)=10+i;
        check_current_zero(&r,&m);
    }
    assert(current_zero==12 && (protection_flags&1) && !r.regulation_fault);
    hottest39=750;
    update_temperature(&r,&m);
    assert(supervisor.stops==1 && !thermal39);
    hottest39=600;
    milliseconds=500;
    update_temperature(&r,&m);
    milliseconds=5499;
    update_temperature(&r,&m);
    assert(!thermal39);
    milliseconds=5500;
    update_temperature(&r,&m);
    assert(supervisor.starts==1 && thermal39==1000 && load.state==PROBE38);
    snapshot68(&window,report68); /* Close the preceding fast-path window. */
    record68(&window,52,1);
    queue_telemetry(&r,&m);
    assert((link_report[0]&255u)==69 && (report68[0]&255u)==52);
    assert(report68[1]==65537 && window.n==0);
    m.temp_mask=1;
    check_current_zero(&r,&m);
    assert(r.regulation_fault & FAULT_TEMP);
}
#endif
int main(void)
{
    for(unsigned pv=18000;pv<=28000;pv+=500){
        begin_trace();
        for(unsigned t=0;t<250;t++)
            sample(t,pv,54000-t*100,70,0);
    }
    for(unsigned trip=1;trip<=8;trip*=2){
        begin_trace();
        sample(1,23000,50000,70,trip);
    }
    begin_trace();
    for(unsigned i=0;i<6;i++) sample(i,23000,i%2?53000:56000,70,0);
    begin_trace();
    sample(1,23000,54000,70,0);
    sample(2,23000,29900,70,0);
    sample(3,23000,29900,70,0);
    sample(4,23000,29900,70,0);
    begin_trace();
    sample(1,23000,53000,1500,0);
    begin_trace();
    thermal39=0;
    sample(1,23000,53000,70,0);
#ifdef CHECK_WINDOW
    live42=pwm_mode42=0;
    protection_flags=current_zero=0;
    check_window();
#endif
    return 0;
}
