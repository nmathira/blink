#ifndef PRINTER_H
#define PRINTER_H

#include "hardware/uart.h"

// Struct representing an ESC/POS UART printer
typedef struct {
  uart_inst_t *uart_id;
  int tx_pin;
  int rx_pin;
  int baud_rate;
} printer_t;

// Initialize the printer (UART setup + ESC/POS reset)
void printer_init(printer_t *printer);

// Print a string and feed a number of lines
void printer_print(printer_t *printer, const char *message, int feed_lines);

void change_to_black(printer_t *printer);
void change_to_red(printer_t *printer);
#endif // PRINTER_H
