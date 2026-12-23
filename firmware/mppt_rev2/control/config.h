#pragma once
/* Bench calibration. No pack enable in either image. */
#ifdef SOLAR52
#define PV_MODE 1u
#else
#define PV_MODE 0u
#endif
enum { PV_MIN=10000u, PV_MAX=30000u,
       OUTPUT_MA=2000u, HOT_STOP=750,
#ifdef BENCH61
       HOT_RESUME=600,
#else
       HOT_RESUME=650,
#endif
       PERIOD42=133,
#ifdef BENCH62
       /* OEM HIN ~14.8 us. Retain the independent overlap ceiling.
        * TIM3 PWM2 ends at wrap so there is no independent final gap. */
       HIN42=119, TAIL42=14,
#else
       HIN42=121, TAIL42=12,
#endif
#ifdef BENCH64
       MAX_OVER42=65 };
static inline unsigned lin_ref64(unsigned w) { return HIN42-1u-w; }
_Static_assert(HIN42==119 && PERIOD42==133 && MAX_OVER42<118,"TIM1 bounds");
#else
       MAX_OVER42=40 };
#endif
#define TARGET44_H
/* V44 paired raw/meter observation on 490 ohms. Bench estimate only. */
enum { CAL_RAW=53167u, CAL_METER=52600u, METER_GOAL44=54600u,
       CENTER44=(1u*METER_GOAL44*CAL_RAW+CAL_METER/2)/CAL_METER,
       CV_RESUME_MV=CENTER44-50u, CV_TARGET_MV=CENTER44+50u,
       RAW_TRIP=CENTER44+350u };
_Static_assert(CENTER44<65000u && HIN42+TAIL42==PERIOD42,"controller range");

enum { CV_REF=CENTER44, STOP42=RAW_TRIP, MPPT_MIN_STEP=100,
       MPPT_MAX_STEP=500, INPUT_RESERVE_MV=500 };
/* Channel order PC3..PC0. Offsets in ADC counts, gain in permille.
 * Do not infer an absolute gain from a single unsynchronised reading. */
static inline unsigned pv_counts(unsigned index,unsigned raw)
{
    static const unsigned offset[4]={0,0,0,0};
    static const unsigned gain[4]={1000,1000,1000,1000};
    return index<4 && raw>offset[index] ?
        ((raw-offset[index])*gain[index]+500u)/1000u : 0;
}
