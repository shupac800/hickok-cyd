/* Real calibration backend, in-memory NVS, and an actual legacy blob fixture. */
#include "pod_calibration.h"
#include "nvs.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

const pod_channel_t pod_channels[POD_CHANNEL_COUNT] = {
    {"BIAS_HI",false,20,100}, {"BIAS_LO",false,5,400}, {"FIL_HI",true,133.333,2048},
#ifdef POD_CURRENT_CHANNEL
    {"PLATE_MA",false,POD_CURRENT_GAIN,2048},
#else
    {NULL,false,0,0},
#endif
    {"GRID_SIG",true,2e6/510e3,2048}, {"PLATE",false,200,2048},
    {"SCREEN",false,200,2048},
#ifdef POD_REV_B
    {"FIL_LO",true,20,2048}, {"LINE_AUX",true,2,2048}
#else
    {"LINE_AUX",false,2,2048}
#endif
};
static const char *names[]={"pod_cal",POD_CURRENT_CAL_NAMESPACE};
static struct { unsigned ns; char key[20]; unsigned char data[1024]; size_t size; } blobs[12];
static unsigned used;
static bool nvs_write_fail;
esp_err_t nvs_flash_init(void) { return ESP_OK; }
esp_err_t nvs_open(const char *name, int mode, nvs_handle_t *h)
{
    (void)mode;
    for (unsigned j=0;j<2;++j) if (!strcmp(name,names[j])) { *h=j; return ESP_OK; }
    assert(0); return ESP_ERR_INVALID_ARG;
}
void nvs_close(nvs_handle_t h) { (void)h; }
esp_err_t nvs_commit(nvs_handle_t h) { (void)h; return ESP_OK; }
esp_err_t nvs_get_blob(nvs_handle_t h,const char *key,void *data,size_t *size)
{
    for (unsigned j=0;j<used;++j) if (blobs[j].ns==h && !strcmp(key,blobs[j].key)) {
        if (*size<blobs[j].size) return ESP_ERR_INVALID_SIZE;
        memcpy(data,blobs[j].data,blobs[j].size); *size=blobs[j].size; return ESP_OK;
    }
    return ESP_ERR_NVS_NOT_FOUND;
}
esp_err_t nvs_set_blob(nvs_handle_t h,const char *key,const void *data,size_t size)
{
    if (nvs_write_fail) return ESP_ERR_NVS_NOT_ENOUGH_SPACE;
    unsigned j=0;
    for (;j<used;++j) if (blobs[j].ns==h && !strcmp(key,blobs[j].key)) break;
    if (j==used) ++used;
    assert(used<=12 && size<=sizeof(blobs[j].data));
    blobs[j].ns=h; snprintf(blobs[j].key,sizeof(blobs[j].key),"%s",key);
    memcpy(blobs[j].data,data,size); blobs[j].size=size; return ESP_OK;
}
#ifndef POD_CAL_TEST_FIXTURE_ONLY
int main(void)
{
    struct { uint32_t magic; uint16_t version, valid; pod_cal_coefficients_t channel[8]; }
        legacy={.magic=0x504f4443u,.version=1,.valid=0xff};
    for (unsigned j=0;j<8;++j) legacy.channel[j]=(pod_cal_coefficients_t){1.02,0};
    /* Old J4 FIL_LO gain 1.02 is deliberately plausible as a current gain.
     * It MUST still be ignored by source semantics, not numerical bounds. */
    nvs_set_blob(0,"voltage",&legacy,sizeof(legacy));
    struct {uint32_t version,count; pod_cal_coefficients_t coefficients; pod_cal_point_t points[16];}
        old_j4={1,1,{1.02,0},{{2,2.04}}};
    nvs_set_blob(0,"points_3",&old_j4,sizeof(old_j4));
    assert(pod_cal_init()==ESP_OK);
    assert(pod_cal_valid(0) && pod_cal_valid(2) && pod_cal_valid(4));
    assert(fabs(pod_cal_apply(4,1)-1.02)<1e-12);
    assert(!pod_cal_valid(3));
    const char *detail;
    bool fit_changed;
    assert(pod_cal_add_point_diagnostic(4,(pod_cal_point_t){.01,.254},&fit_changed,&detail)==ESP_ERR_INVALID_ARG);
    assert(!strcmp(detail,"AC SIGNAL <16 CODES") && fabs(pod_cal_apply(4,1)-1.02)<1e-12);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){-1,115},&fit_changed,&detail)==ESP_ERR_INVALID_ARG);
    assert(!strcmp(detail,"LINE NOMINAL <=0"));
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){105,105},&fit_changed,&detail)==ESP_ERR_INVALID_ARG);
    assert(!strcmp(detail,"LINE REF 110..130 V"));
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){115,115},&fit_changed,&detail)==ESP_OK && !fit_changed);
    assert(!strcmp(detail,"NEED SECOND POINT"));
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){116,125},&fit_changed,&detail)==ESP_OK && !fit_changed);
    assert(!strcmp(detail,"LINE NOM SPAN <4 V"));
    assert(pod_cal_clear(POD_LINE_CAL_CHANNEL)==ESP_OK);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){115,115},&fit_changed,&detail)==ESP_OK);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){125,116},&fit_changed,&detail)==ESP_OK && !fit_changed);
    assert(!strcmp(detail,"LINE REF SPAN <5 V"));
    assert(pod_cal_clear(POD_LINE_CAL_CHANNEL)==ESP_OK);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){110,110},&fit_changed,&detail)==ESP_OK);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){115,115},&fit_changed,&detail)==ESP_OK && !fit_changed);
    assert(!strcmp(detail,"LINE MUST BRACKET 120"));
    assert(pod_cal_clear(POD_LINE_CAL_CHANNEL)==ESP_OK);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){115,115},&fit_changed,&detail)==ESP_OK);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){125,125},&fit_changed,&detail)==ESP_OK && fit_changed);
    assert(pod_cal_add_point_diagnostic(POD_LINE_CAL_CHANNEL,(pod_cal_point_t){130,110},&fit_changed,&detail)==ESP_OK && !fit_changed);
    assert(!strcmp(detail,"LINE FIT GAIN .8..1.2") && fabs(pod_cal_apply(POD_LINE_CAL_CHANNEL,120)-120)<1e-12);
#ifdef POD_A_CURRENT
    bool updated;
    assert(pod_cal_add_point(3,(pod_cal_point_t){0,.2},&updated)==ESP_OK && !updated);
    assert(pod_cal_add_point(3,(pod_cal_point_t){100,100.2},&updated)==ESP_OK && updated);
    assert(fabs(pod_cal_apply(3,50)-50.2)<1e-9);
    assert(pod_cal_add_point_diagnostic(3,(pod_cal_point_t){10,50},&updated,&detail)==ESP_OK && !updated);
    assert(!strcmp(detail,"IP FIT GAIN +/-5%") && fabs(pod_cal_apply(3,50)-50.2)<1e-9);
    assert(pod_cal_init()==ESP_OK && pod_cal_valid(3));
    assert(fabs(pod_cal_apply(3,-50)+49.8)<1e-9);
    assert(pod_cal_valid(4) && fabs(pod_cal_apply(4,1)-1.02)<1e-12);
    for (unsigned j=0;j<used;++j) if (blobs[j].ns==1 && !strcmp(blobs[j].key,"ip2_v1")) {
        /* A 0.5-ohm/Rev B signature cannot be accepted even with a valid fit. */
        uint32_t wrong_shunt=500; memcpy(blobs[j].data+8,&wrong_shunt,sizeof(wrong_shunt));
    }
    assert(pod_cal_init()==ESP_OK && !pod_cal_valid(3) && pod_cal_valid(4));
    assert(pod_cal_add_point(3,(pod_cal_point_t){120,120},&updated)==ESP_ERR_INVALID_ARG);
    puts("pod_calibration RevA-current: semantic source isolation, legacy rejection and voltage preservation PASS");
#else
    assert(!pod_channel_enabled(3));
    puts("pod_calibration RevA-default: J4 disabled, voltage calibration preserved PASS");
#endif
}
#endif
