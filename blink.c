#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "lib/mfrc522.h"
#include "lib/printer.h"
#include "lib/utils.h"
#include "lib/flashstore.h"
#include <string.h>
#include "kvstore.h"

#define UART_ID uart1
#define UART_TX_PIN 4
#define UART_RX_PIN 5
#define BAUD_RATE 9600
#define MFRC_RST_PIN 22
#define MFRC_CS_PIN  17


int main() {
    stdio_init_all();
    printf("USB serial initialized\n");
    // sleep_ms(10000);    // wait for host to open the USB port
    flashstore_init();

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

    printer_t printer = {
    .uart_id = UART_ID,
    .baud_rate = BAUD_RATE,
    .tx_pin = UART_TX_PIN,
    .rx_pin = UART_RX_PIN
    };

    printer_init(&printer);

    char message[64];
    snprintf(message, sizeof(message), "Printer ready to print!!");

    printer_print(&printer, message, 3);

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
        printf("Waiting for card\n\r");
        while(!PICC_IsNewCardPresent(mfrc));
        printf("Selecting card\n\r");
        PICC_ReadCardSerial(mfrc);

        // printf("PICC dump: \n\r");
        // PICC_DumpToSerial(mfrc, &(mfrc->uid));

        printf("Uid is: ");
        for(int i = 0; i < 4; i++) {
            printf("%x ", mfrc->uid.uidByte[i]);
        } printf("\n\r");

        char uid_str[9];
        mfrc522_uid_to_string(mfrc, uid_str);
        printf("Card UID: %s\n", uid_str);

        char buf[9];
        random_string(buf, 8);
        printf("%s\n", buf);
        kv_write_record(uid_str, buf);

        char name_buf[32];
        if (kv_read_from_id(uid_str, name_buf, sizeof(name_buf)) == 0) {
            printf("Found name: %s\n", name_buf);
        } else {
            printf("Key not found!\n");
        }

        char message[64];
        snprintf(message, sizeof(message), "Hey there, %s, [%s]\r\n", name_buf, uid_str);

        printer_print(&printer, message, 3);
    }
}


// // void write_to_printer(const char* message, int feedLines);


// // void write_to_printer(const char* message, int feedLines) {
// //     const uint8_t feed_cmd[] = {0x1B, 0x64, static_cast<uint8_t>(feedLines)};
// //     uart_write_blocking(UART_ID, (const uint8_t*)message, strlen(message));
// //     uart_write_blocking(UART_ID, feed_cmd, sizeof(feed_cmd));
// //     sleep_ms(2500);
// // }
