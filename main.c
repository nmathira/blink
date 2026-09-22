#include "config.h"
#include "hardware/uart.h"
#include "lib/mfrc522.h"
#include "lib/pico_mqtt/pico_mqtt.h"
#include "lib/printer.h"
#include "lib/utils.h"
#include "pico/cyw43_arch.h"

#define UART_ID uart1
#define UART_TX_PIN 4
#define UART_RX_PIN 5
#define BAUD_RATE 9600
#define MFRC_RST_PIN 22
#define MFRC_CS_PIN 17
#define DEBOUNCE_DELAY_MS 2000
// --- Debounce state ---
static uint8_t last_uid[10] = {0};
static uint8_t last_uid_size = 0;
static absolute_time_t last_read_time;

// --- Registration state ---
static volatile bool registered = false;

static printer_t printer;
static char last_uid_str[9] = {0};


void on_command(const char *topic, const char *payload) {
  printf("Received [%s]: %s\n", topic, payload);

  if (strcmp(topic, "event/register_response") == 0) {
    registered = true;
    printf("Registered!\n");

  } else if (strcmp(topic, "pico/command") == 0) {
    if (strcmp(payload, "ping") == 0) {
      mqtt_send("pico/response", "pong");
    }

  } else if (strcmp(topic, "event/tapResponse") == 0) {

    TapResponse resp = {0};
    if (parse_tap_response(payload, &resp)) {
      char print_msg[64];

      change_to_black(&printer);
      snprintf(print_msg, sizeof(print_msg), "-----------------------");
      printer_print(&printer, print_msg, 1);
      sleep_ms(50);

      change_to_red(&printer);
      snprintf(print_msg, sizeof(print_msg), "Hey there, %s, Welcome to M5!",
               resp.name);
      printer_print(&printer, print_msg, 1);
      sleep_ms(50);

      // change_to_black(&printer);
      // snprintf(print_msg, sizeof(print_msg), "You currently have: ");
      // printer_print(&printer, print_msg, 1);
      // sleep_ms(50);

      // change_to_red(&printer);
      // snprintf(print_msg, sizeof(print_msg), "%s", resp.points);
      // printer_print(&printer, print_msg, 1);
      // sleep_ms(50);

      // change_to_black(&printer);
      // snprintf(print_msg, sizeof(print_msg), "M5 Points\r\n", resp.points);
      // printer_print(&printer, print_msg, 2);
      // sleep_ms(50);

      // change_to_black(&printer);
      // snprintf(print_msg, sizeof(print_msg), "You have a streak of ");
      // printer_print(&printer, print_msg, 1);
      // sleep_ms(50);

      // change_to_red(&printer);
      // snprintf(print_msg, sizeof(print_msg), "%s", resp.streak_score);
      // printer_print(&printer, print_msg, 1);
      // sleep_ms(50);

      // change_to_black(&printer);
      // snprintf(print_msg, sizeof(print_msg), "Days.");
      // printer_print(&printer, print_msg, 2);
      // sleep_ms(50);

      // // change_to_black(&printer);
      // snprintf(print_msg, sizeof(print_msg), "See you next time!");
      // printer_print(&printer, print_msg, 1);
      // sleep_ms(25);

      // change_to_black(&printer);
      snprintf(print_msg, sizeof(print_msg), "-----------------------");
      printer_print(&printer, print_msg, 9);
      sleep_ms(50);
    }

    // char *sep = strchr(payload, '|');
    // if (sep != NULL) {
    //   char result[32];
    //   strncpy(result, sep + 1, sizeof(result) - 1);
    //   result[sizeof(result) - 1] = '\0';
    //   printf("Code: %s\n", result);

    //   char print_msg[64];
    //   snprintf(print_msg, sizeof(print_msg), "Hey there, %s! Welcome to
    //   M5!\r\n", result); printer_print(&printer, print_msg, 3);
    // } else {
    //   printf("No delimiter found in tapResponse payload\n");
    // }
  }
}

bool is_same_uid(Uid *uid) {
  if (uid->size != last_uid_size)
    return false;
  for (uint8_t i = 0; i < uid->size; i++) {
    if (uid->uidByte[i] != last_uid[i])
      return false;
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

  // --- MQTT setup ---
  if (!mqtt_setup(WIFI_SSID, WIFI_PASSWORD, MQTT_BROKER_IP, MQTT_CLIENT_ID)) {
    printf("Setup failed!\n");
    return 1;
  }

  mqtt_topic_subscribe("event/register_response", on_command);
  mqtt_topic_subscribe("event/tapResponse", on_command);
  mqtt_topic_subscribe("pico/command", on_command);

  // Poll briefly to let subscriptions confirm before sending register
  absolute_time_t sub_wait = make_timeout_time_ms(500);
  while (absolute_time_diff_us(get_absolute_time(), sub_wait) > 0) {
    mqtt_poll();
    sleep_ms(10);
  }

  // --- Registration loop ---
  printf("Registering with UID: %s\n", DEVICE_UID);
  char combined[20];
  snprintf(combined, sizeof(combined), "%s|%s", DEVICE_UID, READER_DIRECTION);
  mqtt_send("event/register", combined);
  absolute_time_t register_timeout = make_timeout_time_ms(3000);

  while (!registered) {
    mqtt_poll();
    if (absolute_time_diff_us(get_absolute_time(), register_timeout) <= 0) {
      printf("Retrying registration...\n");
      mqtt_send("event/register", DEVICE_UID);
      register_timeout = make_timeout_time_ms(3000);
    }
    sleep_ms(500);
  }

  // --- Hardware init ---
  gpio_init(MFRC_RST_PIN);
  gpio_set_dir(MFRC_RST_PIN, GPIO_OUT);
  gpio_put(MFRC_RST_PIN, 0);
  sleep_ms(10);
  gpio_put(MFRC_RST_PIN, 1);
  sleep_ms(10);

  MFRC522Ptr_t mfrc = MFRC522_Init();
  PCD_Init(mfrc, spi0);

  // Init printer into the global
  printer = (printer_t){.uart_id = UART_ID,
                        .baud_rate = BAUD_RATE,
                        .tx_pin = UART_TX_PIN,
                        .rx_pin = UART_RX_PIN};
  printer_init(&printer);

  char intro_msg[64];
  snprintf(intro_msg, sizeof(intro_msg), "[MQTT] Printer Initialized");
  printer_print(&printer, intro_msg, 9);

  printf("Ready. Waiting for cards...\n");

  // --- Main loop ---
  while (true) {
    mqtt_poll();

    if (!mqtt_is_connected()) {
      sleep_ms(2000);
      int link_status = cyw43_wifi_link_status(&cyw43_state, CYW43_ITF_STA);
      if (link_status != CYW43_LINK_JOIN) {
          printf("[mqtt] WiFi lost, reconnecting...\n");
          cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD,
              CYW43_AUTH_WPA2_AES_PSK, 30000);
      }

      mqtt_reconnect();
      // Resubscribe after reconnect
      mqtt_topic_subscribe("event/register_response", on_command);
      mqtt_topic_subscribe("event/tapResponse", on_command);
      mqtt_topic_subscribe("pico/command", on_command);
      mqtt_topic_subscribe("time_data", on_command);
      continue;
    }

    if (!PICC_IsNewCardPresent(mfrc)) {
      // last_uid_size = 0;
      sleep_ms(50);
      continue;
    }

    if (!PICC_ReadCardSerial(mfrc)) {
      sleep_ms(50);
      continue;
    }

    if (is_same_uid(&mfrc->uid)) {
      int64_t elapsed =
          absolute_time_diff_us(last_read_time, get_absolute_time()) / 1000;
      if (elapsed < DEBOUNCE_DELAY_MS) {
        PICC_HaltA(mfrc);
        sleep_ms(50);
        continue;
      }
    }

    update_last_uid(&mfrc->uid);

    // Store UID string in global so callback can access it
    mfrc522_uid_to_string(mfrc, last_uid_str);
    printf("Card UID: %s\n", last_uid_str);
    char combined[16];
    snprintf(combined, sizeof(combined), "%s|%s", DEVICE_UID, last_uid_str);
    bool ok = mqtt_send("event/tapIn", combined);

    PICC_HaltA(mfrc);
    PCD_StopCrypto1(mfrc);
    sleep_ms(50);
  }
}
