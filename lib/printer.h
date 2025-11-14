#ifndef PRINTER_H
#define PRINTER_H

#include "pico/stdlib.h"
#include "hardware/uart.h"
#include <string.h>
#include <stdint.h>

// Struct representing an ESC/POS UART printer
typedef struct {
    uart_inst_t* uart_id;
    int tx_pin;
    int rx_pin;
    int baud_rate;
} printer_t;

// Initialize the printer (UART setup + ESC/POS reset)
void printer_init(printer_t* printer);

// Print a string and feed a number of lines
void printer_print(printer_t* printer, const char* message, int feed_lines);

#endif // PRINTER_H
