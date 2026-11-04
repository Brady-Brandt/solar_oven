#pragma once
#include <stdint.h>

typedef enum {
    UART_INFO_NULL       = 0,
    UART_INFO_ENABLE     = 20,
    UART_INFO_DISABLE    = 21,
    UART_INFO_FAULT_RST  = 22,
    UART_INFO_TILT_FAULT = 23,
    UART_INFO_ROT_FAULT  = 24,
    UART_INFO_STATUS     = 25,
} UartInfo;


/*
 * @brief Enables communications over uart 
 *
 * Sets up communication over uart to interact with 
 * the motor driver microcontroller
 * 
 */
void communication_init();

/*
 * @brief Attempts to read data from uart buffer 
 *
 * If data is in the uart buffer read it
 * @return data read from uart buffer
 */
UartInfo communication_read();

/*
 * @brief Attempts to write data to uart buffer 
 *
 */
void communication_write(uint8_t value);
