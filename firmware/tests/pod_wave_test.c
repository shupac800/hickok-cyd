/* Host test: cc -std=c11 -Wall -Wextra -Werror -I main tests/pod_wave_test.c main/pod_line.c -lm -o /tmp/pod_wave_test && /tmp/pod_wave_test */
#include "pod_line.h"
#include <math.h>
#include <stdio.h>
#include <assert.h>
#define PI 3.14159265358979323846
static double uniform(void) {
  static uint32_t seed=539;
  seed=1664525u*seed+1013904223u;
  return (seed+0.5)/4294967296.0;
}
/* PLATE and SCREEN use 200 samples (100 ms), the others 400 (200 ms). */
static pod_line_sample_t s[400];
int main(void) {
  for(int mode=0;mode<4;mode++) {
    const int n=mode==1?400:200;
    double maxerr=0, lo=1e9,hi=-1e9; unsigned failures=0;
    for(int f=0;f<6;f++) for(int p=0;p<360;p++) {
      const double freq=(double[]){49.8,50,50.2,59.8,60,60.2}[f];
      for(int i=0;i<n;i++) {
        unsigned t=500*i+(i? (unsigned)(15*(1+sin(i*1.27+p))):0);
        double x=sin(2*PI*freq*t/1e6+p*PI/180);
        double code=mode==0?2048+1780*fabs(x):mode==1?2048+92*x:mode==2?2048+(x>0?1780:1602)*fabs(x):2048-100*fmax(0,x);
        s[i]=(pod_line_sample_t){t,(unsigned)lround(code)};
      }
      pod_wave_signal_t r;
      if(!pod_wave_measure(s,n,mode!=1,&r)){failures++;continue;}
      double value=mode==1?r.rms_counts:(r.mean_counts-2048)*3.0/4096*200;
      double expected=mode==1?92/sqrt(2):(mode==0?1780*2:mode==2?1691*2:-100)/PI*3.0/4096*200;
      if(fabs(value-expected)>maxerr)maxerr=fabs(value-expected);
      lo=fmin(lo,value);hi=fmax(hi,value);
    }
    printf("mode %d: fail %u, min %.4f max %.4f worst error %.4f\n",mode,failures,lo,hi,maxerr);
    assert(failures==0); assert(maxerr<(mode==1?0.25:0.6));
  }
  pod_wave_signal_t r;
  /* Small half-wave and full-wave pulses, 30 counts peak with 2 counts RMS of
   * noise. Noise must not trip the crossings. */
  for(int full=0;full<2;full++) for(int k=0;k<600;k++) {
    const double freq=(double[]){49.8,50,50.2,59.8,60,60.2}[k%6], phase=2*PI*uniform();
    for(int i=0;i<200;i++) {
      unsigned t=500*i+(unsigned)(30*uniform());
      double x=sin(2*PI*freq*t/1e6+phase);
      double noise=2*sqrt(-2*log(uniform()))*cos(2*PI*uniform());
      s[i]=(pod_line_sample_t){t,(unsigned)lround(2048+30*(full?fabs(x):fmax(0,x))+noise)};
    }
    assert(pod_wave_measure(s,200,true,&r));
    assert(fabs(r.mean_counts-2048-30*(full+1)/PI)<0.6);
  }
  for(int i=0;i<200;i++)s[i]=(pod_line_sample_t){500*i,2007};
  assert(pod_wave_measure(s,200,true,&r)&&r.mean_counts==2007&&r.cycles==0);
  assert(pod_wave_measure(s,200,false,&r)&&r.rms_counts==0);
  s[20].at_us+=800; assert(!pod_wave_measure(s,200,true,&r));s[20].at_us-=800;
  s[20].code=4095;assert(!pod_wave_measure(s,200,true,&r));
  for(int i=0;i<200;i++)s[i]=(pod_line_sample_t){500*i, i<100?2048:3000};
  assert(!pod_wave_measure(s,200,true,&r));
  /* LINE AC retains waveform validation, at the same spacing. */
  static pod_line_sample_t line[400];
  for(int f=0; f<6; f++) for(int p=0; p<360; p++) {
    double freq=(double[]){49.8,50,50.2,59.8,60,60.2}[f];
    for(int i=0;i<400;i++) {
      unsigned t=500*i+(i?(unsigned)(15*(1+sin(i*1.27+p))):0);
      line[i]=(pod_line_sample_t){t,(unsigned)lround(2048+383*sin(2*PI*freq*t/1e6+p*PI/180))};
    }
    pod_line_signal_t v;
    assert(pod_line_measure(line,400,&v));
    assert(fabs(v.rms_counts-383/sqrt(2))<0.5);
    assert(fabs(v.frequency_hz-freq)<0.01);
  }
  line[20].at_us+=800;
  pod_line_signal_t v;
  assert(!pod_line_measure(line,400,&v));
  line[20].at_us-=800;
  /* A window averaging far from 2 kSPS is refused. */
  for(int i=0;i<400;i++)line[i].at_us=400*i;
  assert(!pod_line_measure(line,400,&v));
  for(int i=0;i<400;i++)line[i].at_us=680*i;
  assert(!pod_line_measure(line,400,&v));
  puts("PASS");
}
