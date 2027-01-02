/* Exercise the real touch->channel->keypad->SAVE POINT->frame entry path,
 * real calibration backend and NVS failures. The display records actual text. */
#define POD_CAL_TEST_FIXTURE_ONLY
#include "pod_calibration_test.c"
#include "pod_cal_ui.h"
#include "lcd.h"
#include "esp_app_desc.h"
#include "font_data.h"

static TickType_t tick;
static int touch_state, tx, ty;
static char row[321][64];
static uint16_t pixels[320][480];
TickType_t xTaskGetTickCount(void) { return tick; }
void vTaskDelay(TickType_t ticks) { tick+=ticks; }
const char *esp_err_to_name(esp_err_t e)
{ return e==ESP_OK ? "ESP_OK" : e==ESP_ERR_NVS_NOT_ENOUGH_SPACE ? "ESP_ERR_NVS_NOT_ENOUGH_SPACE" : "ESP_ERR_INVALID_ARG"; }
const esp_app_desc_t *esp_app_get_description(void)
{ static const esp_app_desc_t app={.version="test-current"}; return &app; }
void touch_init(void) {}
int touch_raw(int *x,int *y,int *z) { *x=tx; *y=ty; *z=touch_state ? 500 : 0; return touch_state; }
bool saver_start(void) { return false; }
void saver_animate(void) {}
void lcd_orient(unsigned r,bool b,bool i) { (void)r; (void)b; (void)i; }
int lcd_width(void) { return 480; }
int lcd_height(void) { return 320; }
int lcd_font_width(lcd_font_t f) { return f==FONT_SMALL ? FONT_SMALL_W : f==FONT_MEDIUM ? FONT_MEDIUM_W : FONT_BIG_W; }
int lcd_font_height(lcd_font_t f) { return f==FONT_SMALL ? FONT_SMALL_H : f==FONT_MEDIUM ? FONT_MEDIUM_H : FONT_BIG_H; }
void lcd_fill(int x,int y,int w,int h,uint16_t c)
{
    assert(x>=0 && y>=0 && w>=0 && h>=0 && x+w<=480 && y+h<=320);
    for (int j=y;j<y+h;++j) for (int i=x;i<x+w;++i) pixels[j][i]=c;
}
int lcd_text(lcd_font_t f,int x,int y,const char *s,uint16_t fg,uint16_t bg)
{
    assert(x>=0 && y>=0 && x+(int)strlen(s)*lcd_font_width(f)<=480 && y+lcd_font_height(f)<=320);
    if (x==6) {
        snprintf(row[y],sizeof(row[y]),"%s",s);
        size_t n=strlen(row[y]); while(n && row[y][n-1]==' ') row[y][--n]=0;
    }
    const char *chars=f==FONT_SMALL ? font_small_chars : f==FONT_MEDIUM ? font_medium_chars : font_big_chars;
    const uint8_t *bits=f==FONT_SMALL ? font_small_bits : f==FONT_MEDIUM ? font_medium_bits : font_big_bits;
    const int w=lcd_font_width(f),h=lcd_font_height(f),stride=(w+7)/8;
    for (unsigned k=0;s[k];++k) {
        const char *found=strchr(chars,s[k]); const int index=found ? (int)(found-chars) : 0;
        for (int j=0;j<h;++j) for (int i=0;i<w;++i)
            pixels[y+j][x+k*w+i]=(bits[(index*h+j)*stride+i/8] & (0x80>>(i%8))) ? fg : bg;
    }
    return x+(int)strlen(s)*lcd_font_width(f);
}
static void screenshot(const char *path)
{
    FILE *file=fopen(path,"wb"); assert(file);
    fputs("P6\n480 320\n255\n",file);
    for (unsigned y=0;y<320;++y) for (unsigned x=0;x<480;++x) {
        uint16_t p=pixels[y][x];
        const unsigned char rgb[3]={(unsigned char)(((p>>11)&31)*255/31),
            (unsigned char)(((p>>5)&63)*255/63),(unsigned char)((p&31)*255/31)};
        assert(fwrite(rgb,1,3,file)==3);
    }
    fclose(file);
}
static void poll(void) { tick+=20; pod_cal_ui_poll(); }
static void tap(int x,int y)
{ tx=x; ty=y; touch_state=2; poll(); poll(); touch_state=0; poll(); poll(); poll(); }
static void key(char c)
{
    const char *p=strchr("123456789.0<",c); assert(p);
    unsigned k=(unsigned)(p-"123456789.0<"); tap(308+(k%3)*68,56+(k/3)*52);
}
static void reference(const char *text) { for (;*text;++text) key(*text); }
static void save(void) { tap(360,292); }
static void feed(pod_cal_sample_t s)
{
    pod_cal_sample_t samples[POD_CHANNEL_COUNT]={0}; samples[4]=s;
    tick+=310; pod_cal_ui_frame(samples,tick-300);
}
static pod_cal_sample_t good={.nominal_v=.254,.valid=true,.calibratable=true,
                             .raw_min=1923,.raw_max=2173,.count=400,.expected=400};
int main(void)
{
    assert(pod_cal_init()==ESP_OK);
    const float identity[6]={1,0,0,0,1,0};
    assert(pod_cal_save_touch(identity)==ESP_OK && pod_cal_save_flip(true)==ESP_OK);
    bool updated;
    assert(pod_cal_add_point(4,(pod_cal_point_t){.25,.25},&updated)==ESP_OK && updated);
    pod_cal_ui_init(); pod_cal_ui_draw_home_controls();
    tap(75,20);
#ifdef POD_REV_B
    tap(100,145);
#else
    tap(100,155);
#endif
    feed(good); reference(".254");
    const char *reasons[]={"GRID LOCK UNSTABLE","MISSING SAMPLES","ADC HIGH RAIL",
                           "GRID CAL RMS LIMIT","NO ADC REPLY"};
    for (unsigned k=0;k<5;++k) {
        save();
        pod_cal_sample_t bad=good;
        bad.valid=bad.calibratable=false; bad.nominal_v=9999;
        bad.rejection=reasons[k];
        if (k==1) bad.count=399;
        if (k==2) bad.raw_max=4090;
        if (k==4) bad.count=0;
        feed(bad);
        assert(!strcmp(row[164],"LAST SAVE: REJECTED") && !strcmp(row[212],reasons[k]));
        char expected[40]; pod_cal_sample_raw(expected,sizeof(expected),&bad);
        assert(!strcmp(row[188],expected) && pod_cal_point_count(4)==1);
        if (k==2) screenshot("build/host-tests/cal-ui-grid-rejected.ppm");
        feed(good); assert(!strcmp(row[164],"LAST SAVE: REJECTED"));
        assert(!strcmp(row[188],expected)); /* failed-window evidence retained */
    }
    save();
    pod_cal_sample_t samples[POD_CHANNEL_COUNT]={0}; samples[4]=good;
    pod_cal_ui_frame(samples,tick); /* exact requested tick is stale */
    assert(!strcmp(row[164],"WAIT FRESH FRAME") && pod_cal_point_count(4)==1);
    feed(good); feed(good); feed(good);
    assert(pod_cal_point_count(4)==2 && !strcmp(row[212],"FIT UPDATED"));
    assert(fabs(pod_cal_apply(4,.5)-.5)<1e-12);
    save(); assert(!strcmp(row[164],"INPUT ERROR") && !strcmp(row[212],"AC REF MUST BE >0"));
    reference(".254"); save();
    pod_cal_sample_t small=good; small.nominal_v=.01;
    feed(small); feed(small); feed(small);
    assert(!strcmp(row[164],"POINT INPUT REJECTED") && !strcmp(row[212],"AC SIGNAL <16 CODES"));
    assert(pod_cal_point_count(4)==2);
    save(); pod_cal_sample_t large=good; large.nominal_v=2;
    feed(large); feed(large); feed(large);
    assert(!strcmp(row[164],"POINT SAVED; FIT HELD") && !strcmp(row[212],"FIT GAIN 0.25..4"));
    assert(pod_cal_point_count(4)==3 && fabs(pod_cal_apply(4,.5)-.5)<1e-12);
    screenshot("build/host-tests/cal-ui-fit-held.ppm");
    reference(".254"); save(); feed(good); large.nominal_v=.3; feed(large); feed(good);
    assert(!strcmp(row[212],"CAPTURE DRIFT LIMIT") && pod_cal_point_count(4)==3);
    nvs_write_fail=true; save(); feed(good); feed(good); feed(good); nvs_write_fail=false;
    assert(!strcmp(row[212],"STORAGE WRITE FAILED") && pod_cal_point_count(4)==3);
    assert(strstr(row[240],"ESP_ERR_NVS_NOT_ENOUGH_SPACE"));
    save(); tick+=6600; pod_cal_ui_poll();
    assert(!strcmp(row[164],"NO FRESH FRAME") && !strcmp(row[212],"CAPTURE TIMEOUT"));
    tap(50,292); tap(355,106);
#ifdef POD_REV_B
    reference("411");
#else
    reference("111");
#endif
    save();
    assert(!strcmp(row[164],"INPUT ERROR") && !strcmp(row[212],"IP REFERENCE LIMIT"));
    screenshot("build/host-tests/cal-ui-current-input.ppm");
    tap(50,292);
#ifdef POD_REV_B
    tap(100,236); /* Actual Rev B ninth-channel button, through touch polling. */
    assert(!strcmp(row[2],"CALIBRATE Line Adj"));
    assert(!strcmp(row[28],"Enter primary VAC"));
    assert(!strcmp(row[76],"J1 pins 1 and 2"));
    assert(!strcmp(row[52],"Hazardous line voltage"));
    screenshot("build/host-tests/cal-ui-revb-line.ppm");
#else
    tap(355,207);
    assert(!strcmp(row[76],"Aim for 115 VAC"));
    assert(!strcmp(row[52],"then touch SAVE POINT."));
#endif
    reference(".254"); save();
#ifdef POD_REV_B
    assert(!strcmp(row[164],"INPUT ERROR") && !strcmp(row[212],"LINE REF 80..130 V"));
    assert(!strcmp(row[76],"J1 pins 1 and 2"));
#else
    assert(!strcmp(row[164],"INPUT ERROR") && !strcmp(row[212],"LINE REFERENCE LIMIT"));
#endif
    puts("pod_cal_ui: real touch/SAVE/frame path, exact raw evidence, fit/input/storage/stale/current/line guards and LCD bounds PASS");
}
