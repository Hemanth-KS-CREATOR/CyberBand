/*
 * fitband_ui.h
 *
 *  Created on: Nov 28, 2026
 *      Author: CSP
 */

#ifndef INC_FITBAND_UI_H_
#define INC_FITBAND_UI_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    UI_SCREEN_WATCHFACE = 0,
    UI_SCREEN_VITALS,       // Sleep + Heart Rate cards
    UI_SCREEN_WEATHER,      // Weather + AQI
    UI_SCREEN_SPO2,         // Blood Oxygen
    UI_SCREEN_STRESS,       // Stress level
    UI_SCREEN_MUSIC,        // Media controller
    UI_SCREEN_COUNT
} FitbandScreen_t;

typedef struct {
    // Time & Date
    uint8_t hours;          // 0-23
    uint8_t minutes;        // 0-59
    bool isAM;
    const char *dateShort;  // e.g., "08/16"
    const char *dayStr;     // e.g., "TUE"

    // Activity & Health
    uint32_t steps;         // e.g., 46674
    float sleepHours;       // e.g., 8.2f
    uint16_t heartRate;     // e.g., 86
    uint8_t spo2;           // e.g., 98
    uint8_t stress;         // e.g., 23

    // Weather
    const char *city;       // e.g., "Bengaluru"
    int8_t tempC;           // e.g., 25
    int8_t tempHigh;        // e.g., 32
    int8_t tempLow;         // e.g., 21
    uint16_t aqi;           // e.g., 38

    // Media & System
    const char *trackName;  // e.g., "Return"
    const char *artistName; // e.g., "I-Zony"
    bool isPlaying;
    uint8_t songProgress;   // 0-100%
    uint8_t batteryPct;     // 0-100%
    bool bleConnected;
} FitbandState_t;

void Fitband_Render(FitbandScreen_t screen, const FitbandState_t *st);

#endif /* INC_FITBAND_UI_H_ */


