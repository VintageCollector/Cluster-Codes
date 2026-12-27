#pragma once
// User a8.ino hardware: Cory Fowler MCP_CAN API, CS10, 16MHz, 500kbps.
#define AUDI_CS 9
#define AUDI_CLOCK MCP_16MHZ
#define AUDI_BITRATE CAN_500KBPS
#define AUDI_TIMEOUT_MS 1500UL
// Isolated bench: keep ignition/wake traffic alive even before game telemetry.
// Set0 to restore telemetry-controlled ignition OFF behavior.
#define AUDI_BENCH_KEEP_AWAKE 1
#define AUDI_DEBUG_MS 0UL // Disable blocking serial debug flush during driving
// V2 source/trace-backed candidates. User reports RPM/parking working on v1; others need bench verification.
#define AUDI_ENABLE_RPM 1
#define AUDI_ENABLE_SPEED 1
#define AUDI_ENABLE_TEMPERATURE 1
// User-authorized user-mapped Taycan VZE_01 experiment on isolated D4 bench cluster.
// Set0 to remove only this experimental frame; other features are unaffected.
#define AUDI_EXPERIMENTAL_SLI 0
// Recovered working Albert HEX temperature pair, not the DBC physical encoding.
#ifndef AUDI_ALBERT_COOLANT
#define AUDI_ALBERT_COOLANT 0
#endif
#define AUDI_ENABLE_CEL 1
#define AUDI_ENABLE_CRUISE 1
#define AUDI_ENABLE_LIGHTS 1
#define AUDI_ENABLE_WARNINGS 1
#define AUDI_ENABLE_TURNS 1
#define AUDI_ENABLE_AIRBAG_DISPLAY 1 // sourced0x040 lamp/error/belt display requests; no DTC clear
// Source sketch highbeam 0x662 B3=04. Keep this distinct from Gateway_11.
#define AUDI_ENABLE_SOURCE_HIGHBEAM 1
// Front fog -> all-weather request is NOT a confirmed front fog indicator.
#define AUDI_FRONT_FOG_AS_ALLWEATHER 0
// Six button payloads match supplied A6_C7_LOW.ino; one press per edge.
#ifndef AUDI_ENABLE_MENU
#define AUDI_ENABLE_MENU 1
#endif
#define AUDI_MENU_PRESS_MS 120UL
#define AUDI_MENU_RELEASE_MS 120UL

// V2: source-header and A6-trace profile. All still need A8 bench validation.
#define AUDI_SPEED_308_RAW_PER_KMH 64.0f
#define AUDI_ENABLE_GATEWAY_LIGHTS 0
#define AUDI_ENABLE_WAKE 1
#define AUDI_ENABLE_DIMMING 1
#define AUDI_ENABLE_TPMS_SAMPLE 1
#define AUDI_ENABLE_ESP02 1
#define AUDI_ENABLE_GEAR 1
#ifndef AUDI_ENABLE_PHYSICAL_MENU
#define AUDI_ENABLE_PHYSICAL_MENU 1
#endif
// Buttons connect these Arduino inputs to Arduino GND, never cluster12V pins.
#define AUDI_BUTTON_UP 6
#define AUDI_BUTTON_DOWN 7
#define AUDI_BUTTON_LEFT 4
#define AUDI_BUTTON_RIGHT 5
#define AUDI_BUTTON_OK 3

#define AUDI_ENABLE_DISTANCE_DISPLAY 1
#define AUDI_ENABLE_SUSPENSION_OFF_REQUESTS 1 // source candidates; physical clear unverified

// Display-only bench candidates, not physical vehicle controls.
#define AUDI_ENABLE_SPEED_LIMIT_DISPLAY 1
#define AUDI_OVERSPEED_MARGIN_KMH 0
#define AUDI_OVERSPEED_CLEAR_KMH 2
// 393 Byte4 S=06 is INFERRED from supplied P/R/N/D=02/03/04/05.
// Not DBC-verified. Confirm with GearSport bench test; set05 to keep D until verified.
#define AUDI_GEAR_S_BYTE 0x06
// Manual selector is an isolated bench candidate, not established by supplied enum.
#define AUDI_GEAR_M_BYTE 0x07

#define AUDI_ENABLE_ACC_MARKER 1
#define AUDI_ACC_RING_TYPE 0 // DBC field without value labels; bench-verify ring style

#define AUDI_ENABLE_OUTSIDE_TEMPERATURE 1
#define AUDI_ACC_LCD_SET_TEXT 52 // SET/GRA text from related FAS enum; ACC presentation requires bench confirmation

#define AUDI_ENABLE_LANE_INDICATOR 1 // 397 lamp bits only; no gong/vibration/directional warning commands

// Gauge smoothing time constants; 0 disables. Timeout still clears immediately.
#define AUDI_RPM_SMOOTH_MS 250
#define AUDI_SPEED_SMOOTH_MS 200
// A6 source B7=B4 candidate; set0 to restore v7 LCD payload.
#define AUDI_CRUISE_LCD_SOURCE_FLAG 1

#define AUDI_BUTTON_MENU 8 // Main menu selection from supplied A6 sketch

// v8.8: user-requested coolant ID substitution 0x640 -> 0x647.
// Payload retained for bench validation; not independently verified.

// Display-only Motor_18 request. Disable if this cluster rejects the candidate.
#define AUDI_ENABLE_OIL_RPM_LIMIT 1
#define AUDI_OIL_LIMIT_COLD_C 40
#define AUDI_OIL_LIMIT_WARM_C 80
#define AUDI_OIL_LIMIT_COLD_RPM 4000
#define AUDI_OIL_LIMIT_WARM_RPM 7000

#define AUDI_DUAL_COOLANT_IDS 1 // Send matching 0x640 and 0x647 temperature payloads; bench experiment.

#define AUDI_ACC_LEAD_INDEX 250 // Experimental fixed LCD position when real lead detected; not measured distance.

#define AUDI_MPG_SMOOTH_MS 1000UL // Consumption pulse smoothing; milliseconds.

// 0 mirrored, 1 low only, 2 high only, 3 mirrored plus 107 gear
#define A8_MANUAL_LAYOUT 0
