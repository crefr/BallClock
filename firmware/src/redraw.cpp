#include "redraw.h"

#include <Arduino.h>
#include <FastLED.h>
#include <GyverNTP.h>
#include <Looper.h>

#include "RunningGFX.h"
#include "brezline.h"
#include "config.h"
#include "font_3x5_diag.h"
#include "font_4x5.h"
#include "matrix.h"
#include "palettes.h"
#include "settings.h"
#include "snake.h"
#include "running.h"

#include "hall_handler.h"

ADCFilt photo(PHOTO_PIN, 14);

struct GradData {
    GradData(int x0, int y0, int w, int h, int angle) {
        uint16_t hypot = sqrt(w * w + h * h) / 2;
        cx = x0 + w / 2;
        cy = y0 + h / 2;
        sx = cos(radians(angle)) * hypot;
        sy = sin(radians(angle)) * hypot;
        len = sqrt(sx * sx + sy * sy) * 2;
    }

    int16_t cx, cy;
    int16_t sx, sy;
    uint16_t i = 0, len;
    uint8_t pal;
    uint8_t bright;
    uint8_t scale;
    uint32_t count;
};

static void applyBright() {
    if (db[kk::auto_bright]) {
        int adc_min = db[kk::adc_min];
        int adc_max = db[kk::adc_max];

        if (adc_min == adc_max) {  // div 0
            matrix.setBright(((int)db[kk::bright_min] + (int)db[kk::bright_max]) / 2);
        } else {
            int bright = map(photo.getFilt(), adc_min, adc_max, db[kk::bright_min], db[kk::bright_max]);
            matrix.setBright(constrain(bright, 0, 255));
        }
    } else {
        matrix.setBright(db[kk::bright]);
    }
}

#define DOT_FADE_PRD 100
#define DOT_ACTIVE_PRD 400

static void dots_synced(int x1, int x2) {
    uint32_t color = matrix.getColor24(); // background
    uint32_t color1 = matrix.getLED(x1, 2);
    uint32_t color2 = matrix.getLED(x2, 4);

    uint16_t ms = NTP.ms() + NTP.second() * 1000;

    uint16_t fade_prd = db[kk::clock_fade_period];
    // fade_prd ... 0.5s fade_prd ... 1s
    // fade_out inactive fade_in active

    //! ANIMATION CYCLE = 1 SEC

    const uint16_t half_period = 500;

    if (ms < fade_prd ) {
        // fade out
        fract8 blend_factor = ms * 255 / fade_prd;
        color1 = (uint32_t)blend(color1, color, blend_factor);
        color2 = (uint32_t)blend(color2, color, blend_factor);
    } else if (ms < half_period) {
        // inactive
        color2 = color1 = color;
    } else if (ms < half_period + fade_prd) {
        // fade in
        fract8 blend_factor = (half_period + fade_prd - ms) * 255 / fade_prd;
        color1 = (uint32_t)blend(color1, color, blend_factor);
        color2 = (uint32_t)blend(color2, color, blend_factor);
    }

    matrix.setLED(x1, 2, color1);
    matrix.setLED(x2, 4, color2);
}

static void dots(int x1, int x2) {
    uint32_t color = matrix.getColor24(); // background
    uint32_t color1 = matrix.getLED(x1, 2);
    uint32_t color2 = matrix.getLED(x2, 4);

    uint16_t fade_prd = db[kk::clock_fade_period];
    uint16_t active_prd = db[kk::clock_dots_active_period];

    uint16_t period = (fade_prd + active_prd) * 2;

    static uint32_t rel_ms = 0;

    static uint32_t last_ms = millis();
    uint32_t cur_ms = millis();

    rel_ms += cur_ms - last_ms;
    last_ms = cur_ms;
    while (rel_ms > period) rel_ms -= period;


    if (rel_ms < fade_prd ) {
        // fade out
        fract8 blend_factor = rel_ms * 255 / fade_prd;
        color1 = (uint32_t)blend(color1, color, blend_factor);
        color2 = (uint32_t)blend(color2, color, blend_factor);
    } else if (rel_ms < fade_prd + active_prd) {
        // inactive
        color2 = color1 = color;
    } else if (rel_ms < active_prd + 2 * fade_prd) {
        // fade in
        fract8 blend_factor = (active_prd + 2 * fade_prd - rel_ms) * 255 / fade_prd;
        color1 = (uint32_t)blend(color1, color, blend_factor);
        color2 = (uint32_t)blend(color2, color, blend_factor);
    }

    matrix.setLED(x1, 2, color1);
    matrix.setLED(x2, 4, color2);
}

static void drawClock() {
    uint8_t font = db[kk::clock_style].toInt();
    if (!font) return;

    matrix.setModeDiag();

    if (!NTP.synced()) {
        matrix.setFont(gfx_font_3x5);
        matrix.setCursor(1, 1);
        matrix.print("--");
        matrix.setCursor(12, 1);
        matrix.print("--");
        return;
    }

    Datime dt(NTP);

    switch (db[kk::clock_style].toInt()) {
        case 1:
            matrix.setFont(gfx_font_3x5);

            matrix.setCursor(1, 1);
            if (dt.hour < 10) matrix.print(' ');
            matrix.print(dt.hour);

            matrix.setCursor(11, 1);
            if (dt.minute < 10) matrix.print(0);
            matrix.print(dt.minute);

            dots(9, 9);
            break;

        case 2:
            matrix.setFont(font_3x5_diag);

            matrix.setCursor(1, 1);
            if (dt.hour < 10) matrix.print(' ');
            matrix.print(dt.hour);

            matrix.setCursor(11, 1);
            if (dt.minute < 10) matrix.print(0);
            matrix.print(dt.minute);

            dots(9, 9);
            break;

        case 3:
            matrix.setFont(font_4x5);

            if (dt.hour >= 10) {
                matrix.setCursor(1, 1);
                matrix.print(dt.hour / 10);
            }
            matrix.setCursor(5, 1);
            matrix.print(dt.hour % 10);

            matrix.setCursor(11, 1);
            matrix.print(dt.minute / 10);
            matrix.setCursor(15, 1);
            matrix.print(dt.minute % 10);

            dots(9, 10);
            break;
    }
}

static void drawBack() {
    uint32_t count = (millis() / 64) * db[kk::back_speed].toInt();
    uint8_t pal = db[kk::back_pal];
    uint8_t scale = db[kk::back_scale];
    uint8_t bright = db[kk::back_bright];

    matrix.setModeXY();

    switch (db[kk::back_mode].toInt()) {
        // none
        case 0:
            matrix.clear();
            break;

        // grad
        case 1: {
            GradData data(0, 0, matrix.width(), matrix.height(), db[kk::back_angle]);
            data.pal = pal;
            data.bright = bright;
            data.count = count;
            data.scale = scale;

            brezLine(data.cx - data.sx, data.cy + data.sy, data.cx + data.sx, data.cy - data.sy, false, &data, [](int x, int y, void* vdata) {
                GradData& data = *((GradData*)vdata);
                uint32_t color = getPaletteColor(data.pal, (uint32_t)data.i * (0xffff / 64) * data.scale / data.len + data.count * 2, data.bright);
                data.i++;

                brezLine(x - data.sy, y - data.sx, x + data.sy, y + data.sx, true, &color, [](int x, int y, void* color) {
                    matrix.setLED(x, y, *((uint32_t*)color));
                });
            });
        } break;

        // perlin
        case 2:
            for (int y = 0; y < matrix.height(); y++) {
                for (int x = 0; x < matrix.width(); x++) {
                    if (matrix.ledXY(x, y) < 0) continue;
                    uint32_t col = getPaletteColor(pal, inoise16(x * scale * 64, y * scale * 64, count * 32), bright);
                    matrix.setLED(x, y, col);
                }
            }
            break;
    }
}

static void highlightDot(int x, int y, int hue) {
    const int x_coords[] = {x, x+1, x+1, x, x-1, x-1, x};
    const int y_coords[] = {y-1, y, y+1, y+1, y, y-1, y};
    for (int i = 0; i < 7; i++) {
        matrix.setLED(x_coords[i], y_coords[i], CRGB(CHSV(hue + 10*i, 255, 255)).as_uint32_t());
    }
}

static void drawHallStatus() {
    matrix.setModeDiag();

    if (!db[kk::ball2] && hall2.magnet) {
        highlightDot(3, 1, hall2.getHue());
    }

    if (!db[kk::ball3] && hall1.magnet) {
        highlightDot(13, 2, hall1.getHue());
    }
}

uint8_t hue = 0;
extern RunningGFX * running_str_ptr;

LP_TIMER_("redraw", 50, []() {
    Looper.thisTimer()->restart(50);

    bool night_mode = false;
    if (db[kk::night_mode]) {
        Datime dt = NTP;
        int day_secs = dt.daySeconds();
        int start = db[kk::night_start_time].toInt();
        int end   = db[kk::night_end_time].toInt();

        night_mode = (start <= end)
            ? (day_secs >= start && day_secs <= end)
            : (day_secs >= start || day_secs <= end);
    }

    applyBright();
    matrix.setColor24(night_mode ? db[kk::night_color] : db[kk::clock_color]);

    switch (db[kk::mode].toInt()) {
        case 0: {   // clock mode
            // we do not have photo sensor
            // if (db[kk::night_mode] && photo.getFilt() < db[kk::night_trsh].toInt()) {


            if (night_mode) {
                matrix.clear();
                drawClock();
            } else {
                drawBack();
                drawClock();
            }
        } break;

        case 1: {
            matrix.clear();

            snake.tick();
            snake.draw(hue);
            hue++;
        } break;

        case 2: {
            static uint8_t counter = 0;

            if (counter != 0) {
                counter--;
                break;
            }
            counter = db[kk::running_str_speed].toInt() - 1;

            running_str_ptr->tickManual();
        } break;
    }

    drawHallStatus();

    matrix.update();
});
