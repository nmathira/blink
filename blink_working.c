#include "lib/mfrc522.h"
#include "hardware/uart.h"
#include "pico/stdlib.h"

#define MFRC_RST_PIN 22
#define MFRC_CS_PIN  17
#define UART_PRINTER_RX 2
#define UART_PRINTER_TX 1
#define UART_ID uart0

#define BAUD_RATE 9600


void main() {
    stdio_init_all();
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");
    sleep_ms(500);
    printf("Hello!");

    // uart_init(uart0, BAUD_RATE);

    // // Set up the pins
    // gpio_set_function(UART_PRINTER_TX, GPIO_FUNC_UART);
    // gpio_set_function(UART_PRINTER_RX, GPIO_FUNC_UART);

    // // 8 data bits, no parity, 1 stop bit (8N1)
    // uart_set_format(uart0, 8, 1, UART_PARITY_NONE);

    // // Disable flow control (printer’s DTR/RTS not used)
    // uart_set_hw_flow(uart0, false, false);

    sleep_ms(5000);

    printf("Hello!");

    // const uint8_t init_cmd[] = {0x1B, 0x40};
    // uart_write_blocking(UART_ID, init_cmd, sizeof(init_cmd));

    // // Print simple text
    // const char msg[] = "Hello from Raspberry Pi Pico!\r\n";
    // uart_write_blocking(UART_ID, (const uint8_t*)msg, sizeof(msg) - 1);

    // // Feed 3 lines (ESC d 3)
    // const uint8_t feed_cmd[] = {0x1B, 0x64, 0x03};
    // uart_write_blocking(UART_ID, feed_cmd, sizeof(feed_cmd));

    // // Cut paper (GS V 0)
    // const uint8_t cut_cmd[] = {0x1D, 0x56, 0x00};
    // uart_write_blocking(UART_ID, cut_cmd, sizeof(cut_cmd));


    gpio_init(MFRC_RST_PIN);
    gpio_set_dir(MFRC_RST_PIN, GPIO_OUT);

    gpio_put(MFRC_RST_PIN, 0);
    sleep_ms(10);
    gpio_put(MFRC_RST_PIN, 1);
    sleep_ms(10);


    sleep_ms(5000);
    printf("Hello!");

    MFRC522Ptr_t mfrc = MFRC522_Init();
    PCD_Init(mfrc, spi0);

    // char test_result = PCD_SelfTest(mfrc);
    // printf("About to do self test");

    // if (test_result == 0) {
    //     printf("Self Test:  SUCCESS");
    // } else {
    //     printf("Self Test: FAILED");
    // }
    printf("TxControlReg: 0x%02X\n", PCD_ReadRegister(mfrc, TxControlReg));

    // PCD_Reset(mfrc);
    // sleep_ms(50);
    // PCD_Init(mfrc, spi0);


    while(1) {
        //Wait for new card
        printf("Waiting for card\n\r");
        while(!PICC_IsNewCardPresent(mfrc));
        //Select the card
        printf("Selecting card\n\r");
        PICC_ReadCardSerial(mfrc);

        //Show UID on serial monitor
        printf("PICC dump: \n\r");
        PICC_DumpToSerial(mfrc, &(mfrc->uid));

        //Authorization with uid
        printf("Uid is: ");
        for(int i = 0; i < 4; i++) {
            printf("%x ", mfrc->uid.uidByte[i]);
        } printf("\n\r");
    }
}