#include "sensors.h"
#include "debug.h"
#include "hardware/pio.h"
#include "hardware/irq.h"
#include "hardware/clocks.h"
#include "pulsewidth.pio.h"
#include "hardware/adc.h"
#include "hardware/watchdog.h"
#include "state.h"
#include "pins.h"
#include <hardware/timer.h>
#include <pico/time.h>
#include <stdint.h>
#include <math.h>

#define TIMER_PERIOD_US ((uint32_t)((1/10.0) * 1000000))

static uint32_t next_time = 0;

#define sm 0
#define CAPACITANCE (1.1 * 100*1e-9)

/*
 * Right now debating if we should use a 555 monostable circuit to measure temp
 * Or use the ADCs. ADCS seem to be a bit more accurate, but less precise. Not using
 * them for temperature would also free them up for other needs. Either way I need to
 * calibrate them anyway so I don't think it will matter that much. Right Now I have the 
 * code and circuits built for both.
 *
 * ADC        -> Voltage divider into non inverting op amp with gain ~1.25
 * MONOStable -> Use PIO to trigger a 555 monostable circuit and measure the pulse width 
 */

#define CONVERSION_FACTOR (3.3f / (1 << 12))
#define OP_AMP_GAIN       (1 + 2200.0f / 8200.0f)
#define VOLTAGE_DIVIDER_R 27000.0f
#define ADC_TO_RESISTANCE(val) VOLTAGE_DIVIDER_R / (3.3f / ((CONVERSION_FACTOR * val) / OP_AMP_GAIN) - 1)

#define BETA  3892.0f
#define R0    100000.0f
#define RESISTANCE_TO_TEMP(resistance) (298*BETA) / (298*logf(resistance/R0) + BETA) - 273

#define FILTER_SIZE 16

volatile static uint32_t adc_samples[FILTER_SIZE];
volatile static uint32_t pio_samples[FILTER_SIZE];
static uint8_t  adc_sample_index = 0;
static uint8_t  pio_sample_index = 0;

volatile uint32_t last_interrupt_time = 0;

static void pio0_irq0_handler() {
    last_interrupt_time = time_us_32();
    while (!pio_sm_is_rx_fifo_empty(pio0, sm)) {
        uint32_t raw = pio_sm_get(pio0, sm);
        uint32_t high_time = UINT32_MAX - raw;
        pio_samples[pio_sample_index++] = high_time;
        pio_sample_index %= FILTER_SIZE;
    }
    pio_interrupt_clear(pio0, 0);
}

static int time_var = 0;
static void adc_irq_handler(){
    hw_clear_bits(&PICO_DEFAULT_TIMER_INSTANCE()->intr, 1 << 2);
    time_var++;
    if(time_var == 10){
        time_var = 0;
        if(time_is_up())
            gpio_xor_mask(1 << PIN_TIMER_BUZZER);
        else if (time_is_paused())
            goto read_adc;
        else
            program_state.timer--;
        *(uint32_t*)(WATCHDOG_BASE + WATCHDOG_SCRATCH0_OFFSET) = program_state.timer;
    }
read_adc:
    adc_select_input(2);
    adc_samples[adc_sample_index++] = adc_read();
    adc_sample_index %= FILTER_SIZE;
    
    next_time = PICO_DEFAULT_TIMER_INSTANCE()->timelr + TIMER_PERIOD_US;
    PICO_DEFAULT_TIMER_INSTANCE()->alarm[2] = next_time;
}

//const PIO pio = pio0;

void sensors_init(){
    PIO pio = pio0;
    uint offset = pio_add_program(pio, &pulsewidth_program);

    pio_sm_config c = pulsewidth_program_get_default_config(offset);

    pio_gpio_init(pio, PIN_MONO_TRIGGER);
    gpio_init(PIN_MONO_INPUT);
    gpio_set_dir(PIN_MONO_INPUT, GPIO_IN);

    // Set pin directions
    sm_config_set_out_pins(&c, PIN_MONO_TRIGGER, 1);
    sm_config_set_out_pin_count(&c, 1);
    sm_config_set_in_pins(&c, PIN_MONO_INPUT);
    sm_config_set_in_pin_count(&c, 1);
    sm_config_set_set_pins(&c, PIN_MONO_TRIGGER, 1);
    sm_config_set_set_pin_count(&c, 1);
    sm_config_set_jmp_pin(&c, PIN_MONO_INPUT);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_NONE);

    pio_sm_init(pio, sm, offset, &c);

    pio_sm_set_consecutive_pindirs(pio, sm, PIN_MONO_TRIGGER, 1, true);
    pio_sm_set_consecutive_pindirs(pio, sm, PIN_MONO_INPUT, 1, false);
 
    irq_set_exclusive_handler(PIO0_IRQ_0, pio0_irq0_handler);
    pio_set_irq0_source_enabled(pio0, pis_interrupt0, true);
    irq_set_enabled(PIO0_IRQ_0, true);
    pio_sm_set_enabled(pio, sm, true);

    adc_init();
    adc_gpio_init(PIN_TEMP_ADC);
    hardware_alarm_claim(2);
    irq_set_exclusive_handler(TIMER_IRQ_2, adc_irq_handler);
    irq_set_priority(TIMER_IRQ_2, 0);
    irq_set_enabled(TIMER_IRQ_2, true);
    PICO_DEFAULT_TIMER_INSTANCE()->inte |= 1 << 2;
    next_time = PICO_DEFAULT_TIMER_INSTANCE()->timelr + TIMER_PERIOD_US;
    PICO_DEFAULT_TIMER_INSTANCE()->alarm[2] = next_time;

    debug_info("Clock Speed: %d Hz\n", clock_get_hz(clk_sys));
    debug_info("PIO ENABLED\n");
}


// used to monitor the pio state machine
// if the resistor gets unplugged the state machine will hang
// this function acts as a watchdog and will reset the sm
// if this is detected
void monitor_pio(){
    uint32_t current = time_us_32();
    // use a very conservative 100 ms
    if(current - last_interrupt_time > 100000){
        pio_sm_set_enabled(pio0, sm, false);
        pio_sm_clear_fifos(pio0, sm);
        pio_sm_restart(pio0, sm);
        last_interrupt_time = current;
        pio_sm_set_enabled(pio0, sm, true);
    }
}


void sensors_compute_temperature(){
    // need 64 bits or else overflow
    uint64_t pio_avg = 0;
    uint32_t adc_avg = 0;
    for(int i = 0; i < FILTER_SIZE; i++){
        pio_avg += pio_samples[i];
        adc_avg += adc_samples[i];
    }
    float seconds = ((float)(pio_avg / FILTER_SIZE) * 2) / 125000000.0f;
    float pio_resistance = (seconds / CAPACITANCE);
    program_state.sensor1 = RESISTANCE_TO_TEMP(pio_resistance);

    float adc_resistance = ADC_TO_RESISTANCE(((float)adc_avg / FILTER_SIZE));
    program_state.sensor2 = RESISTANCE_TO_TEMP(adc_resistance);

    float ftemp = (program_state.sensor1 + program_state.sensor2) / 2.0f;
    //data sent to adafruit will always be in fahrenheit
    program_state.temperature = (uint16_t)roundf(ftemp * 1.8f + 32.0f);
}
