#include "pico/stdlib.h"

int main() {
    stdio_init_all();  // enables USB serial output
    sleep_ms(2000);    // wait for host to open the USB port

    while (true) {
        printf("Hello from Pico!\n");
        sleep_ms(1000);
    }

    return 0;
}
