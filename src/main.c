#include <pico/time.h>
#include <pico/types.h>
#include <stdbool.h>
#include <stdint.h>
#include "display.h"
#include "font.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/watchdog.h"
#include "hardware/rtc.h"
#include "debug.h"
#include "sensors.h"
#include "wifi.h"
#include "ui.h"
#include "state.h"
#include "pins.h"
#include "touchscreen.h"
#include "https.h"
#include "communication.h"

ProgramState program_state = {0};

int main() {
    program_state.timer =  1 << 15 | 60;

    if(watchdog_enable_caused_reboot()){
        program_state.timer = *(uint32_t*)(WATCHDOG_BASE + WATCHDOG_SCRATCH0_OFFSET);
        if(!time_is_paused())
            add_repeating_timer_ms(5000,adafruit_send_temperatue,NULL,&ada_timer);
    }

    rtc_init();
    debug_init();
    touchscreen_init();
    display_init();
    communication_init();

    display_background_color(NDSU_GREEN);
    display_draw_text("Solar Oven", 100, 50, NDSU_YELLOW, FONT_24PT);


    sensors_init();
    if(wifi_init() == PICO_ERROR_NONE){
        if(wifi_connect(SSID, PASSWD) == PICO_ERROR_NONE){
            debug_info("Connected to Wifi\n");
        } else{
            debug_err("Failed to Connect to Wifi\n");
        }
    }
    // init buzzer timer
    gpio_init(PIN_TIMER_BUZZER);
    gpio_set_dir(PIN_TIMER_BUZZER, GPIO_OUT);
    gpio_put(PIN_TIMER_BUZZER, 0);
    get_data_from_flash();
    display_draw_text("WIFI: ", 5, TASKBAR_Y, NDSU_YELLOW, FONT_9PT);
    sync_rtc();
    watchdog_enable(3000, true);

    program_state.sensor1 = 0;
    program_state.sensor2 = 50;

    ui_display_btns();
    program_state.temperature = 68;
    while (1){
        watchdog_update();
        monitor_pio();
        sensors_compute_temperature();

        // settings screen doesn't need to be included here since its contents are static
        if(program_state.screen == HOME_SCREEN)
            ui_draw_timer_and_temp();
        else if (program_state.screen == DIAGNOSTICS_SCREEN)
            ui_draw_diagnostics_screen();

        uint8_t c = communication_read();
        switch (c) {
            case UART_INFO_NULL:
                break;
            case UART_INFO_ROT_FAULT:
                set_rot_fault();
                ui_display_fault_image();
                break;
            case UART_INFO_TILT_FAULT:
                set_tilt_fault();
                ui_display_fault_image();
                break;
            case UART_INFO_STATUS:
                debug_info("Status Received\n");
                break;
            default:
                debug_err("Invalid UART CMD: %d\n", c);
                break;
        }

        ui_display_wifi_status();
        ui_display_time();
        ui_check_btns();
        debug_pin_on();
    }
}
