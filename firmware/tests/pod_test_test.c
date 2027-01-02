#include "pod_test.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static int64_t now;
static pod_test_t s;
static void poll(bool ok, unsigned mask, bool inhibited)
{ now+=20000; pod_test_poll(&s,ok,(uint8_t)mask,now,inhibited); }
static void wait_ms(unsigned ms)
{ for (unsigned k=0;k<ms/20;++k) poll(s.press.ok,s.press.mask,false); }
static void reset(void) { s=(pod_test_t){0}; now=1000000; poll(true,0,false); }
static pod_test_observation_t observation(void)
{
    wait_ms(160);
    pod_test_observation_t o={.press=s.press,.start_us=now,.uninterrupted=true,
        .valid=127,.calibrated=127,.conditions={-2,6.3,150,130,100,5,.25},
        .gm={.valid=true,.us=1500,.ip_mean_ma=5,.reason="COMPUTED PROVISIONAL"}};
    wait_ms(300); o.end_us=now;
    return o;
}
static void frame(pod_test_observation_t o) { pod_test_frame(&s,&o,now); }
static double shown(pod_gm_average_t *a, double us, double at_s, unsigned epoch)
{ pod_gm_average(a,us,(int64_t)(at_s*1e6),epoch); return a->shown; }
static bool near(double a, double b) { return fabs(a-b)<1e-6; }
static void average(void)
{
    pod_gm_average_t a={0};
    /* The first reading shows at once; then the mean of the last five. */
    assert(near(shown(&a,2600,1,1),2600) && near(shown(&a,2620,1.6,1),2610));
    shown(&a,2640,2.2,1); shown(&a,2620,2.8,1);
    assert(near(shown(&a,2620,3.4,1),2620) && a.n==5);
    assert(near(shown(&a,2650,4,1),2630) && a.n==5);
    /* One stray reading is averaged, not followed. */
    const double before=a.shown;
    assert(fabs(shown(&a,2900,4.6,1)-before)<60 && a.n==5);
    assert(shown(&a,2630,5.2,1)<2700 && a.n==5);
    /* A real change is followed from its second reading, in either direction. */
    a=(pod_gm_average_t){0};
    for (unsigned k=0;k<5;++k) shown(&a,6000,k*.6,1);
    shown(&a,5000,3,1); assert(near(shown(&a,5010,3.6,1),5005) && a.n==2);
    shown(&a,6000,4.2,1); assert(near(shown(&a,6010,4.8,1),6005));
    /* Alternating noise never restarts; a gap or a new press does. */
    a=(pod_gm_average_t){0};
    for (unsigned k=0;k<20;++k) shown(&a,k&1?2700:2500,k*.6,1);
    assert(a.n==5);
    assert(near(shown(&a,2400,30,1),2400) && a.n==1);
    assert(near(shown(&a,1500,30.6,2),1500) && a.n==1);
    /* Through the state machine: raw stays raw, the held value is the mean. */
    reset(); poll(true,TEST_P4NL,false);
    pod_test_observation_t o=observation(); o.gm.us=1500; frame(o);
    o=observation(); o.gm.us=1520; frame(o);
    assert(s.result_valid && near(s.result.gm.us,1520) && near(s.gm_average.shown,1510));
    /* A rejected reading does not enter the mean. */
    o=observation(); o.gm.valid=false; o.gm.us=9000; o.gm.reason="GRID DISTORTION"; frame(o);
    assert(!s.result_valid && near(s.gm_average.shown,1510));
    o=observation(); o.gm.us=1510; frame(o); poll(true,0,false);
    assert(s.hold && near(s.gm_average.shown,1510));
    poll(true,TEST_P4NL,false); o=observation(); o.gm.us=1000; frame(o);
    assert(near(s.gm_average.shown,1000));
}
int main(void)
{
    average();
    reset(); poll(true,TEST_P4NL,false); poll(true,0,false);
    assert(!s.result_valid && !strcmp(s.status,"NO VALID CAPTURE"));
    poll(true,TEST_P4NL,false); pod_test_observation_t o=observation(); frame(o);
    assert(s.result_valid && s.live && !s.hold);
    poll(true,0,false); assert(s.result_valid && s.hold && s.result.gm.us==1500);
    poll(true,TEST_P4NL,false); assert(!s.result_valid); frame(o); assert(!s.result_valid);
    o=observation(); frame(o); assert(s.result_valid);
    o=observation(); o.gm.no_response=true; o.gm.us=0; frame(o);
    assert(!s.result_valid && s.gm_diagnostic && s.ip_live && s.gm_average.n==0);
    o.fault="GM CAL REQUIRED"; frame(o);
    assert(!s.gm_diagnostic && !s.result_valid);
    o=observation(); frame(o); assert(s.result_valid && !s.gm_diagnostic);
    o.gm.valid=false; o.gm.reason="SAMPLES/CLIP"; frame(o); assert(!s.result_valid);
    /* Gm rejection leaves plate current; an invalid or stale one does not. */
    assert(s.ip_live);
    o.fault="INPUT INVALID"; frame(o); assert(s.ip_live && !s.result_valid); o.fault=NULL;
    o.valid&=~(1u<<COND_IP); frame(o); assert(!s.ip_live); o.valid=127;
    o.calibrated&=~(1u<<COND_IP); frame(o); assert(!s.ip_live); o.calibrated=127;
    ++o.press.epoch; frame(o); assert(!s.ip_live);
    poll(true,0,false); assert(!s.hold); frame(o); assert(!s.ip_live);
    poll(true,TEST_P4L,false); o=observation(); frame(o); wait_ms(10000);
    assert(!s.result_valid && !strcmp(s.status,"STALE CAPTURE"));
    o=observation(); frame(o); assert(s.result_valid);
    poll(false,0,false); assert(!s.result_valid && !s.hold);
    poll(true,TEST_P4L,false); o=observation(); frame(o);
    poll(true,TEST_P4L,true); assert(!s.result_valid);
    poll(true,TEST_P4NL|TEST_P4L,false); assert(!strcmp(s.status,"P4 UNLOCK: NO GM"));
    poll(true,0,false); wait_ms(180); poll(true,TEST_P4NL,false); o=observation(); o.uninterrupted=false; frame(o);
    assert(!s.result_valid); o=observation(); o.fault="GM CAL REQUIRED"; frame(o); assert(!s.result_valid);
    o=observation(); o.start_us=s.press.since_us; frame(o); assert(!s.result_valid);
    o=observation(); frame(o); now+=200000; pod_test_poll(&s,true,TEST_P4NL,now,false);
    assert(!s.result_valid && !strcmp(s.status,"POLL GAP"));
    reset(); poll(true,TEST_P6,false); assert(!s.result_valid);
    poll(true,TEST_P5|TEST_P6,false); o=observation(); frame(o); assert(!s.result_valid);
    poll(true,0,false); poll(true,TEST_P5,false); o=observation(); frame(o); assert(s.gas_baseline);
    poll(true,TEST_P5|TEST_P6,false);
    frame(o); assert(s.gas_baseline && !s.result_valid); /* old crossing frame */
    o=observation(); o.conditions[COND_BIAS]=-1.8; o.conditions[COND_IP]=5.4; frame(o);
    assert(s.gas_complete && fabs(s.delta_bias_v-.2)<1e-9 && fabs(s.delta_ip_ma-.4)<1e-9);
    poll(true,0,false); assert(s.hold && s.gas_complete);
    poll(true,TEST_P5,false); o=observation(); frame(o);
    poll(true,0,false); assert(!s.result_valid && !strcmp(s.status,"GAS INCOMPLETE"));
    poll(true,TEST_P5,false); o=observation(); frame(o); poll(false,0,false); assert(!s.gas_baseline);
    poll(true,TEST_P5,false); o=observation(); frame(o); poll(true,TEST_P5|TEST_P6,false);
    o=observation(); o.valid &= ~(1u<<COND_IP); frame(o);
    assert(s.gas_complete && !(s.delta_valid & (1u<<COND_IP)));
    poll(true,TEST_P7,false); o=observation(); frame(o);
    assert(s.result_valid && strstr(pod_test_context(TEST_P7),"incoming-mains") &&
           strstr(pod_test_context(TEST_P7),"adjusted primary"));
    for (unsigned m=TEST_P1;m<=TEST_P3;m*=2) {
        poll(true,m,false); o=observation(); o.gm.valid=false; frame(o); assert(s.result_valid);
        assert(strstr(pod_test_context(m),"no Gm"));
    }
    /* Independent 20 ms reader survives display delays and detects entire
     * release/repress sequences between renders through its epoch. */
    reset();
    pod_test_stamp_t sensor={0};
    pod_test_sensor(&sensor,true,TEST_P4NL,now,false);
    pod_test_sensed(&s,sensor,now,false);
    for (unsigned k=0;k<30;++k) {
        now+=20000; pod_test_sensor(&sensor,true,TEST_P4NL,now,false);
    }
    pod_test_sensed(&s,sensor,now,false);
    assert(s.press.epoch==sensor.epoch && s.press.since_us==sensor.since_us);
    o=(pod_test_observation_t){.press=s.press,.start_us=now-300000,.end_us=now,
                              .uninterrupted=true,.gm={.valid=true,.us=1234}};
    frame(o); assert(s.result_valid);
    now+=20000; pod_test_sensor(&sensor,true,0,now,false);
    now+=20000; pod_test_sensor(&sensor,true,TEST_P4NL,now,false);
    pod_test_sensed(&s,sensor,now,false); assert(!s.result_valid);
    frame(o); assert(!s.result_valid);
    now+=20000; pod_test_sensor(&sensor,false,0,now,false);
    pod_test_sensed(&s,sensor,now,false); assert(!strcmp(s.status,"SWITCH FAULT"));
    /* PCF raw 00->02->22->20->00 and 00->02->20->00.
     * Logical NL=8, L=16 (raw port bits 5 and 1 respectively). */
    for (unsigned overlap=0;overlap<2;++overlap) {
        reset(); poll(true,TEST_P4L,false); o=observation(); frame(o); assert(s.result_valid);
        if (overlap) poll(true,TEST_P4L|TEST_P4NL,false);
        poll(true,TEST_P4NL,false); o=observation(); frame(o);
        assert(!s.result_valid && s.lock_cycle);
        poll(true,0,false); wait_ms(60); poll(true,TEST_P4NL,false);
        o=observation(); frame(o); assert(!s.result_valid); /* transient all-up */
        poll(true,0,false); wait_ms(180); assert(!s.lock_cycle);
        poll(true,TEST_P4NL,false); o=observation(); frame(o); assert(s.result_valid);
    }
    puts("pod_test_test: P1-P7 epochs, HOLD, freshness, faults, gas ordering and provenance PASS");
}
