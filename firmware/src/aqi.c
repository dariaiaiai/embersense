#include "aqi.h"

#include <math.h>

/* US-EPA PM2.5 -> AQI breakpoint table: {C_lo, C_hi, I_lo, I_hi}. */
typedef struct {
    float c_lo, c_hi;
    int i_lo, i_hi;
} aqi_bp_t;

static const aqi_bp_t PM25_BREAKPOINTS[] = {
    {  0.0f,  12.0f,   0,  50},
    { 12.1f,  35.4f,  51, 100},
    { 35.5f,  55.4f, 101, 150},
    { 55.5f, 150.4f, 151, 200},
    {150.5f, 250.4f, 201, 300},
    {250.5f, 350.4f, 301, 400},
    {350.5f, 500.4f, 401, 500},
};
static const int N_BP = (int)(sizeof(PM25_BREAKPOINTS) / sizeof(PM25_BREAKPOINTS[0]));

int aqi_from_pm25(float pm25_ugm3)
{
    if (pm25_ugm3 < 0.0f) {
        pm25_ugm3 = 0.0f;
    }
    /* EPA truncates the reported concentration to 0.1 ug/m^3. */
    float c = floorf(pm25_ugm3 * 10.0f) / 10.0f;

    for (int i = 0; i < N_BP; ++i) {
        const aqi_bp_t *b = &PM25_BREAKPOINTS[i];
        if (c <= b->c_hi) {
            float slope = (float)(b->i_hi - b->i_lo) / (b->c_hi - b->c_lo);
            float aqi = slope * (c - b->c_lo) + (float)b->i_lo;
            int result = (int)(aqi + 0.5f);  /* round to nearest */
            return result < 0 ? 0 : result;
        }
    }
    return 500;  /* above the table -> capped at hazardous maximum */
}

aqi_category_t aqi_category(int aqi)
{
    if (aqi <= 50) return AQI_GOOD;
    if (aqi <= 100) return AQI_MODERATE;
    if (aqi <= 150) return AQI_UNHEALTHY_SENSITIVE;
    if (aqi <= 200) return AQI_UNHEALTHY;
    if (aqi <= 300) return AQI_VERY_UNHEALTHY;
    return AQI_HAZARDOUS;
}

const char *aqi_category_name(aqi_category_t cat)
{
    switch (cat) {
    case AQI_GOOD: return "Good";
    case AQI_MODERATE: return "Moderate";
    case AQI_UNHEALTHY_SENSITIVE: return "Unhealthy for Sensitive Groups";
    case AQI_UNHEALTHY: return "Unhealthy";
    case AQI_VERY_UNHEALTHY: return "Very Unhealthy";
    case AQI_HAZARDOUS: return "Hazardous";
    default: return "Unknown";
    }
}

const char *co2_air_quality(float co2_ppm)
{
    if (co2_ppm < 600.0f) return "Excellent";
    if (co2_ppm < 1000.0f) return "Good";
    if (co2_ppm < 1500.0f) return "Moderate";
    if (co2_ppm < 2000.0f) return "Poor";
    return "Unhealthy";
}
