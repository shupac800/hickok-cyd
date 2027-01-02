#include "pod_gm.h"
#include "pod_profile.h"
#include "pod_test.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define TAU 6.2831853071795864769
#define N 400
static pod_line_sample_t g[N], i[N];
static pod_gm_scale_t scale = { .grid_v_per_code=.00234375,
    .current_ma_per_code=.01, .current_zero_code=2048, .current_offset_ma=1.25,
    .current_nominal_ma_per_code=.01,
    .rail_low=70, .rail_high=4087, .max_grid_peak_v=4.6, .max_current_peak_ma=500 };
static void signal(double hz, double phase, double gm, double shift, double drive, int background, bool pulses)
{
    for (unsigned k=0; k<N; ++k) {
        /* Actual four-slot timing, plus deterministic scheduling jitter. */
        const unsigned tg = 100+500*k+(unsigned)(12*(1+sin(.71*k)));
        const unsigned ti = 300+500*k+(unsigned)(12*(1+sin(.61*k)));
        const double xg=TAU*hz*tg*1e-6+phase, xi=TAU*hz*ti*1e-6+phase;
        const double vg=drive*sqrt(2)*sin(xg);
        const double envelope = pulses ? fabs(sin(xi)) : 1;
        const double bg = background ? 8*fabs(sin(xi+.31))+.7*cos(4*xi-.2) : 0;
        const double ip=5+bg+gm/1000*drive*sqrt(2)*sin(xi+shift)*envelope;
        g[k]=(pod_line_sample_t){tg, (unsigned)lround(2059+vg/scale.grid_v_per_code)};
        i[k]=(pod_line_sample_t){ti, (unsigned)lround(2048+ip/scale.current_ma_per_code)};
    }
}
static pod_gm_result_t measure(double hz) { return pod_gm_measure(g,N,i,N,hz,&scale); }
static void near(double actual, double expected, double tolerance)
{
    if (fabs(actual-expected)>tolerance) fprintf(stderr,"actual %.9f expected %.9f tolerance %.9f\n",actual,expected,tolerance);
    assert(fabs(actual-expected)<=tolerance);
}
static void capture(pod_gm_result_t r, bool qualified)
{
    pod_test_t state={0};
    for (int64_t t=1000000;t<=1500000;t+=20000)
        pod_test_poll(&state,true,TEST_P4NL,t,false);
    pod_test_observation_t o={.press=state.press,.start_us=1200000,.end_us=1500000,
        .uninterrupted=true,.valid=127,.calibrated=127,.gm=r};
    pod_test_frame(&state,&o,1500000);
    assert(state.result_valid==qualified && state.gm_diagnostic==!qualified);
    if (!qualified) {
        assert(state.result.gm.valid && state.result.gm.no_response);
        assert(!strcmp(state.status,"CURRENT PATH UNVERIFIED") && state.gm_average.n==0);
    }
    pod_test_poll(&state,true,0,1520000,false);
    assert(state.hold==qualified && !state.gm_diagnostic);
}
int main(void)
{
    for (unsigned hz=50; hz<=60; hz+=10) for (unsigned p=0;p<4;++p) {
        signal(hz,.7*p,4000,0,.25,0,false);
        pod_gm_result_t r=measure(hz); assert(r.valid);
        near(r.us,4000,15); near(r.quadrature_us,0,15);
        near(r.grid_rms_v,.25,.001); near(r.ip_mean_ma,6.25,.03);
        assert(r.cycles>=9 && r.samples==400);
        signal(hz,.7*p,0,0,.5,0,false); r=measure(hz); assert(r.valid); near(r.us,0,1e-6);
        signal(hz,.7*p,0,0,.5,1,false); r=measure(hz); assert(r.valid); near(r.us,0,45);
        signal(hz,.7*p,4000,0,.5,1,false); r=measure(hz); assert(r.valid); near(r.us,4000,55);
        signal(hz,.7*p,4000,.6,.5,1,false); r=measure(hz); assert(r.valid);
        near(r.us,4000*cos(.6),55); near(r.quadrature_us,4000*sin(.6),55);
        signal(hz,.7*p,-4000,0,.5,1,false); r=measure(hz); assert(r.valid); near(r.us,-4000,55);
        signal(hz,.7*p,4000,0,.5,1,true); r=measure(hz); assert(r.valid);
        /* Full-cycle fundamental weighting, NOT the peak slope or Hickok scale. */
        near(r.us,4000*8/(3*3.141592653589793),70);
    }
    signal(60,.4,4000,0,0,0,false); assert(!measure(60).valid);
    signal(60,.4,4000,0,.02,0,false); assert(!measure(60).valid);
    signal(60,.4,4000,0,.25,0,false); g[5].code=4090; assert(!measure(60).valid);
    signal(60,.4,4000,0,.25,0,false); i[5].code=0; assert(!measure(60).valid);
    signal(60,.4,4000,0,.25,0,false); i[90].at_us+=1000; assert(!measure(60).valid);
    signal(60,.4,4000,0,.25,0,false); assert(!pod_gm_measure(g,N,i,N-1,60,&scale).valid);
    assert(!measure(0).valid); assert(!measure(NAN).valid);
    for (unsigned k=0;k<N;++k) i[k].at_us+=300000;
    assert(!measure(60).valid);
    signal(60,.4,4000,0,.25,0,false);
    for (unsigned k=0;k<N;++k) g[k].code+=(int)lround(150*sin(3*TAU*60*g[k].at_us*1e-6));
    pod_gm_result_t odd=measure(60);
    assert(!odd.valid && !strcmp(odd.reason,"GRID DISTORTION") && odd.grid_other_rms_v>.2);
    /* Energy unrelated to the line frequency is still rejected. */
    signal(60,.4,4000,0,.25,0,false);
    for (unsigned k=0;k<N;++k) g[k].code+=(int)lround(150*sin(TAU*87*g[k].at_us*1e-6));
    assert(!measure(60).valid);
    /* Full-wave bias ripple belongs on J5. It is about twice the drive at the
     * bench readings (597 mV total, 254 mV fundamental); also try 3 V bias.
     * The tube responds to all of it through a pulsed envelope. */
    const double bias[]={1.12,3};
    for (unsigned b=0;b<2;++b) for (unsigned hz=50;hz<=60;hz+=10) for (unsigned p=0;p<8;++p) {
        signal(hz,.4*p,0,0,.25,0,false);
        for (unsigned k=0;k<N;++k) {
            const double xg=TAU*hz*g[k].at_us*1e-6+.4*p, xi=TAU*hz*i[k].at_us*1e-6+.4*p;
            const double rg=-bias[b]*(TAU/4*fabs(sin(xg+.37))-1), ri=-bias[b]*(TAU/4*fabs(sin(xi+.37))-1);
            g[k].code=(unsigned)lround(2048+(.25*sqrt(2)*sin(xg)+rg)/scale.grid_v_per_code);
            i[k].code=(unsigned)lround(2048+(5+4*(.25*sqrt(2)*sin(xi)+ri)*fabs(sin(xi)))/scale.current_ma_per_code);
        }
        pod_gm_result_t r=measure(hz);
        if (!r.valid) fprintf(stderr,"%s ripple %.4f other %.4f\n",r.reason,r.grid_ripple_rms_v,r.grid_other_rms_v);
        assert(r.valid);
        near(r.us,4000*8/(3*3.141592653589793),70); near(r.grid_rms_v,.25,.004);
        if (!b) near(r.grid_ripple_rms_v,.54,.02);
    }
    pod_gm_scale_t bad=scale; bad.grid_v_per_code=NAN;
    assert(!pod_gm_measure(g,N,i,N,60,&bad).valid);
    /* Rev B quantization: ~0.268 mA/code. This is a separate measurement-chain
     * test, with an explicit 100 uS (2.5%) bound at 4 mS, not meter tuning. */
    scale.current_ma_per_code=3.0/4096*POD_CURRENT_GAIN;
#ifdef POD_A_CURRENT
    scale.grid_v_per_code=3.0/4096*2e6/510e3;
#endif
    scale.current_nominal_ma_per_code=scale.current_ma_per_code;
    scale.max_current_peak_ma=POD_CURRENT_MAX_MA;
    /* Actual estimator -> P4 state -> release. Numeric zero is not a diagnosis. */
    signal(60,.4,4000,0,.25,0,false);
    for (unsigned k=0;k<N;++k) i[k].code=2048;
    pod_gm_result_t zero=measure(60);
    assert(zero.valid && zero.no_response); near(zero.us,0,1e-6); capture(zero,false);
    for (unsigned k=0;k<N;++k) i[k].code=2200; /* flat nonzero DC */
    zero=measure(60); assert(zero.valid && zero.no_response); capture(zero,false);
    /* A real current waveform with no correlated response remains ambiguous. */
    signal(60,.4,0,0,.5,1,false);
    zero=measure(60); assert(zero.valid && zero.no_response); capture(zero,false);
    /* A small resolvable response is not rejected by a fixed tube-Gm cutoff. */
    signal(60,.4,400,0,.5,0,false);
    pod_gm_result_t small=measure(60); assert(small.valid && !small.no_response);
    near(small.us,400,100); capture(small,true);
    /* Near-zero in-phase Gm with real quadrature response is not a dead path. */
    signal(60,.4,4000,TAU/4,.5,0,false);
    small=measure(60); assert(small.valid && !small.no_response);
    near(small.us,0,100); near(small.quadrature_us,4000,100); capture(small,true);
    for (unsigned p=0;p<8;++p) {
        signal(60,.4*p,4000,0,.25,1,false);
        pod_gm_result_t r=measure(60); assert(r.valid); near(r.us,4000,100);
    }
#ifdef POD_A_CURRENT
    scale.current_offset_ma=0;
    for (unsigned negative=0;negative<2;++negative) {
        signal(60,.4,4000,0,.25,0,false);
        for (unsigned k=0;k<N;++k) {
            double phase=TAU*60*i[k].at_us*1e-6+.4;
            i[k].code=(unsigned)lround(2048+(negative ? -1 : 1)*1700*fabs(sin(phase)));
        }
        pod_wave_signal_t wave;
        assert(pod_wave_measure(i,N,true,&wave)); /* a valid, modest-mean periodic frame */
        assert(measure(60).valid); /* in-range crest ~3748 / 348 */
        i[100].code=negative ? 96 : 4000;
        pod_gm_result_t rejected=measure(60); assert(!rejected.valid);
        pod_test_t state={0};
        pod_test_poll(&state,true,TEST_P4NL,1000000,false);
        pod_test_observation_t o={.press=state.press,.start_us=1200000,.end_us=1500000,
                                 .uninterrupted=true,.gm=rejected};
        pod_test_frame(&state,&o,1500000); assert(!state.result_valid);
        /* Even a software gain that pulls the result below 125 mA cannot
         * legalize an ADC crest beyond the AMC3301 nominal linear input. */
        scale.current_ma_per_code=scale.current_nominal_ma_per_code*.95;
        assert(!measure(60).valid);
        scale.current_ma_per_code=scale.current_nominal_ma_per_code;
    }
#endif
    puts("pod_gm_test: analytic DC/rectified/pulsed, phase/sign, staggered timing and rejection PASS");
}
