#include "printer.h"
#include <hardware/gpio.h>
#include <pico/time.h>
#include <string.h>

void printer_init(printer_t *printer) {
  uart_init(printer->uart_id, printer->baud_rate);
  gpio_set_function(printer->tx_pin, GPIO_FUNC_UART);
  gpio_set_function(printer->rx_pin, GPIO_FUNC_UART);
  uart_set_format(printer->uart_id, 8, 1, UART_PARITY_NONE);
  uart_set_hw_flow(printer->uart_id, false, false);

  // ESC/POS initialize command
  const uint8_t init_cmd[] = {0x1B, 0x40};
  uart_write_blocking(printer->uart_id, init_cmd, sizeof(init_cmd));
  sleep_ms(500);
}

void printer_print(printer_t *printer, const char *message, int feed_lines) {
  uart_write_blocking(printer->uart_id, (const uint8_t *)message,
                      strlen(message));

  const uint8_t feed_cmd[] = {0x1B, 0x64, (uint8_t)feed_lines};
  uart_write_blocking(printer->uart_id, feed_cmd, sizeof(feed_cmd));
}

void change_to_red(printer_t *printer) {
// Red
  uint8_t red[] = {0x1b, 0x72, 0x01};
  uart_write_blocking(printer->uart_id, red, sizeof(red));
}

void change_to_black(printer_t *printer) {
// Red
  uint8_t black[] = {0x1b, 0x72, 0x00};
  uart_write_blocking(printer->uart_id, black, sizeof(black));
}