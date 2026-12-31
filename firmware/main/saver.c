// SPDX-License-Identifier: MIT
// Original geometric screensaver for the public release. No acquired artwork.
#include "saver.h"
#include "lcd.h"
#include "esp_timer.h"
#include "touch.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
static int x, y, dx=2, dy=2;
static int64_t next;
bool saver_start(void) { x=8; y=8; next=0; lcd_fill(0,0,lcd_width(),lcd_height(),0); return true; }
void saver_animate(void) {
    int64_t now=esp_timer_get_time();
    if(now<next)return;
    next=now+40000;
    lcd_fill(x,y,40,24,0);
    x+=dx; y+=dy;
    if(x<=0 || x+40>=lcd_width())dx=-dx;
    if(y<=0 || y+24>=lcd_height())dy=-dy;
    lcd_fill(x,y,40,24,0x07e0);
}

void saver_run(void) {
    if(!saver_start())return;
    int touched=0;
    for(;;) { int rx,ry,z; if(touch_raw(&rx,&ry,&z)) {if(++touched>=2)return;} else touched=0;
        saver_animate(); vTaskDelay(pdMS_TO_TICKS(10)); }
}
