#pragma once

#include <GyverDBFile.h>
#include <AutoOTA.h>

extern GyverDBFile db;
extern AutoOTA ota;

DB_KEYS(
    kk,
    wifi_ssid,
    wifi_pass,
    show_ip,

    ntp_gmt,
    ntp_host,

    alarm_time,
    alarm_on,
    alarm_song,
    mode,       // 0 - clock, 1 - snaky, 2 - running string
    snake_control, // 0 - joystick, 1 - buttons
    running_str,
    running_str_speed,

    ball2_slider_left,
    ball2_slider_right,
    ball2,

    ball3_slider_left,
    ball3_slider_right,
    ball3,

    bright,
    auto_bright,
    bright_min,
    bright_max,
    adc_min,
    adc_max,

    night_mode,
    night_color,
    night_trsh,
    night_start_time,
    night_end_time,

    clock_style,
    clock_color,
    clock_fade_period, // fade in/out for dots in ms
    clock_dots_active_period, // active period of dots in ms

    back_mode,  // 0 none, 1 grad, 2 perlin
    back_pal,
    back_speed,
    back_angle,
    back_scale,
    back_bright

);
