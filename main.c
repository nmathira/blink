#include "hardware/uart.h"
#include "lib/mfrc522.h"
#include "lib/printer.h"
#include "lib/utils.h"
#include "lib/pico_mqtt/pico_mqtt.h"
#include "config.h"

#define UART_ID uart1
#define UART_TX_PIN 4
#define UART_RX_PIN 5
#define BAUD_RATE 9600
#define MFRC_RST_PIN 22
#define MFRC_CS_PIN 17

#define DEBOUNCE_DELAY_MS 2000

static uint8_t last_uid[10] = {0};
static uint8_t last_uid_size = 0;
static absolute_time_t last_read_time;

bool is_same_uid(Uid *uid) {
    if (uid->size != last_uid_size) return false;
    for (uint8_t i = 0; i < uid->size; i++) {
        if (uid->uidByte[i] != last_uid[i]) return false;
    }
    return true;
}

void update_last_uid(Uid *uid) {
    last_uid_size = uid->size;
    for (uint8_t i = 0; i < uid->size; i++) {
        last_uid[i] = uid->uidByte[i];
    }
    last_read_time = get_absolute_time();
}

int main() {
  stdio_init_all();
  printf("USB serial initialized\n");


  if (!mqtt_setup(WIFI_SSID, WIFI_PASSWORD, MQTT_BROKER_IP, MQTT_CLIENT_ID)) {
    printf("Setup failed!\n");
    return 1;
  }

  mqtt_topic_subscribe("pico/command", on_message);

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

  printer_t printer = {.uart_id = UART_ID,
                       .baud_rate = BAUD_RATE,
                       .tx_pin = UART_TX_PIN,
                       .rx_pin = UART_RX_PIN};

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

  // PCD_Reset(mfrc);
  // sleep_ms(50);
  // PCD_Init(mfrc, spi0);
  //
  //

  int count = 0;
  absolute_time_t next_send = make_timeout_time_ms(5000);

  while (true) {
      mqtt_poll();

      if (!PICC_IsNewCardPresent(mfrc)) {
          // No card present - reset last UID so the same card
          // can trigger again after it's been removed
          last_uid_size = 0;
          sleep_ms(50);
          continue;
      }

      if (!PICC_ReadCardSerial(mfrc)) {
          sleep_ms(50);
          continue;
      }

      // Check debounce: ignore same card within DEBOUNCE_DELAY_MS
      if (is_same_uid(&mfrc->uid)) {
          int64_t elapsed = absolute_time_diff_us(last_read_time, get_absolute_time()) / 1000;
          if (elapsed < DEBOUNCE_DELAY_MS) {
              PICC_HaltA(mfrc);
              sleep_ms(50);
              continue;
          }
      }

      update_last_uid(&mfrc->uid);


      printf("Uid is: ");
      for (int i = 0; i < 4; i++) {
        printf("%x ", mfrc->uid.uidByte[i]);
      }
      printf("\n\r");

      char uid_str[9];
      mfrc522_uid_to_string(mfrc, uid_str);
      printf("Card UID: %s\n", uid_str);

      char buf[9];
      random_string(buf, 8);
      printf("%s\n", buf);

      char message[64];
      snprintf(message, sizeof(message), "Hey there, %s,\r\n",
               uid_str);

      printer_print(&printer, message, 3);
      bool r1 = mqtt_send("pico/tapIn",uid_str);


      // YOUR CARD LOGIC HERE
      printf("Card detected!\n");
      PICC_DumpDetailsToSerial(&mfrc->uid);

      PICC_HaltA(mfrc);
      PCD_StopCrypto1(mfrc);
      sleep_ms(50);
  }
}

// // void write_to_printer(const char* message, int feedLines);

// // void write_to_printer(const char* message, int feedLines) {
// //     const uint8_t feed_cmd[] = {0x1B, 0x64,
// static_cast<uint8_t>(feedLines)};
// //     uart_write_blocking(UART_ID, (const uint8_t*)message,
// strlen(message));
// //     uart_write_blocking(UART_ID, feed_cmd, sizeof(feed_cmd));
// //     sleep_ms(2500);
// // }
