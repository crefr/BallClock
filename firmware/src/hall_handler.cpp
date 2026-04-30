#include <Arduino.h>

#include "Looper.h"
#include "config.h"
#include "esp32-hal-gpio.h"
#include "servo_handler.h"

#include "hall_handler.h"

void IRAM_ATTR hall1_interrupt_rise_handler() {
    hall1.magnet = false;
}

void IRAM_ATTR hall1_interrupt_fall_handler() {
    hall1.time = millis();
    hall1.magnet = true;
}

void IRAM_ATTR hall2_interrupt_rise_handler() {
    hall2.magnet = false;
}

void IRAM_ATTR hall2_interrupt_fall_handler() {
    hall2.time = millis();
    hall2.magnet = true;
}

void hall_sensors_setup() {
    attachInterrupt(digitalPinToInterrupt(HALL_1), hall1_interrupt_rise_handler, RISING);
    attachInterrupt(digitalPinToInterrupt(HALL_2), hall2_interrupt_rise_handler, RISING);

    attachInterrupt(digitalPinToInterrupt(HALL_1), hall1_interrupt_fall_handler, FALLING);
    attachInterrupt(digitalPinToInterrupt(HALL_2), hall2_interrupt_fall_handler, FALLING);
}


void hall_state::tick() {
    if (! magnet) return;

    if (time < 0) return;

    if (static_cast<long>(millis()) - time > close_wait_time) {
        ball.close();
        time = -1;
    }
}


extern ball_info balls[ball_count];

hall_state hall1(balls[1], HALL_1);
hall_state hall2(balls[0], HALL_2);

LP_TICKER([](){
    hall1.tick();
    hall2.tick();
});
