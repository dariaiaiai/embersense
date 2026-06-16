/*
 * Air Quality Index (AQI) computation -- Environmental Engineering.
 *
 * Converts a PM2.5 mass concentration (ug/m^3) to a US-EPA AQI value using the
 * official piecewise-linear breakpoint table, plus a coarse CO2 indoor-air
 * classification. This is the environmental-monitoring core of the sensor node.
 */
#ifndef EMBERSENSE_AQI_H
#define EMBERSENSE_AQI_H

typedef enum {
    AQI_GOOD = 0,
    AQI_MODERATE,
    AQI_UNHEALTHY_SENSITIVE,
    AQI_UNHEALTHY,
    AQI_VERY_UNHEALTHY,
    AQI_HAZARDOUS
} aqi_category_t;

/* US-EPA AQI from a 24-hour PM2.5 concentration (ug/m^3). Result in [0,500]. */
int aqi_from_pm25(float pm25_ugm3);

/* AQI category band for an AQI value. */
aqi_category_t aqi_category(int aqi);

/* Human-readable label for a category. */
const char *aqi_category_name(aqi_category_t cat);

/* Coarse indoor-air classification from a CO2 concentration (ppm). */
const char *co2_air_quality(float co2_ppm);

#endif /* EMBERSENSE_AQI_H */
