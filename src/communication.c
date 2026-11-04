#include "communication.h"
#include "debug.h"
#include "hardware/uart.h"
#include "hardware/gpio.h"
#include "pins.h"
#include <stdint.h>

void communication_init(){
    uart_init(uart0, 115200);
    gpio_init(PIN_COMM_TX);
    gpio_init(PIN_COMM_RX);

    gpio_set_function(PIN_COMM_RX, GPIO_FUNC_UART);
    gpio_set_function(PIN_COMM_TX, GPIO_FUNC_UART);
}

UartInfo communication_read(){
    uint8_t value = 0;
    if(uart_is_readable(uart0))
        uart_read_blocking(uart0, &value, 1);
    return value;
}


void communication_write(uint8_t value){
    if(uart_is_writable(uart0))
        uart_write_blocking(uart0,&value, 1);
}
