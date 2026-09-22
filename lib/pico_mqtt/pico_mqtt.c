#include "pico_mqtt.h"
#include "lwip/apps/mqtt.h"
#include "lwip/ip_addr.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include <stdio.h>
#include <string.h>

static mqtt_client_t *client;
static volatile bool connected = false;
static char broker_ip_str[32];
static char client_id_str[32];

static mqtt_receive_cb_t user_receive_cb = NULL;
static char incoming_topic[128];
static char incoming_payload[512];
static size_t incoming_payload_len = 0;
static bool message_pending = false; // <-- flag for main loop

static void incoming_topic_cb(void *arg, const char *topic, u32_t tot_len) {
  if (!topic)
    return;
  strncpy(incoming_topic, topic, sizeof(incoming_topic) - 1);
  incoming_topic[sizeof(incoming_topic) - 1] = '\0';
  incoming_payload_len = 0;
}

static void incoming_data_cb(void *arg, const u8_t *data, u16_t len,
                             u8_t flags) {
  if (!data || len == 0)
    return;

  if (incoming_payload_len + len >= sizeof(incoming_payload) - 1)
    len = sizeof(incoming_payload) - 1 - incoming_payload_len;

  memcpy(incoming_payload + incoming_payload_len, data, len);
  incoming_payload_len += len;

  if (flags & MQTT_DATA_FLAG_LAST) {
    incoming_payload[incoming_payload_len] = '\0';
    incoming_payload_len = 0;
    message_pending = true; // signal main loop, don't call cb here
  }
}

static void sub_request_cb(void *arg, err_t result) {
  if (result == ERR_OK)
    printf("[mqtt] Subscribed OK\n");
  else
    printf("[mqtt] Subscribe failed: %d\n", result);
}

static void connection_cb(mqtt_client_t *c, void *arg,
                          mqtt_connection_status_t status) {
  if (status == MQTT_CONNECT_ACCEPTED) {
    printf("[mqtt] Connected to broker\n");
    connected = true;
    mqtt_set_inpub_callback(c, incoming_topic_cb, incoming_data_cb, NULL);
  } else {
    printf("[mqtt] Disconnected, status: %d\n", status);
    connected = false;
  }
}

static void pub_cb(void *arg, err_t result) {
  if (result != ERR_OK)
    printf("[mqtt] Publish failed: %d\n", result);
}

static bool wifi_connect(const char *ssid, const char *pass) {
  if (cyw43_arch_init()) {
    printf("[mqtt] cyw43_arch_init failed\n");
    return false;
  }
  cyw43_arch_enable_sta_mode();
  printf("[mqtt] Connecting to WiFi '%s'...\n", ssid);
  if (cyw43_arch_wifi_connect_timeout_ms(ssid, pass, CYW43_AUTH_WPA2_AES_PSK,
                                         30000)) {
    printf("[mqtt] WiFi failed\n");
    return false;
  }
  uint8_t *ip = (uint8_t *)&cyw43_state.netif[0].ip_addr.addr;
  printf("[mqtt] WiFi connected! IP: %d.%d.%d.%d\n", ip[0], ip[1], ip[2],
         ip[3]);
  return true;
}

static bool broker_connect(void) {
  client = mqtt_client_new();
  if (!client) {
    printf("[mqtt] Failed to create client\n");
    return false;
  }

  struct mqtt_connect_client_info_t ci = {
      .client_id = client_id_str,
      .client_user = NULL,
      .client_pass = NULL,
      .keep_alive = 60,
      .will_topic = NULL,
  };

  ip_addr_t broker_ip;
  if (!ip4addr_aton(broker_ip_str, &broker_ip)) {
    printf("[mqtt] Invalid broker IP: %s\n", broker_ip_str);
    return false;
  }

  err_t err =
      mqtt_client_connect(client, &broker_ip, 1883, connection_cb, NULL, &ci);
  if (err != ERR_OK) {
    printf("[mqtt] Connect failed: %d\n", err);
    return false;
  }

  for (int i = 0; i < 5000 && !connected; i++) {
    cyw43_arch_poll();
    sleep_ms(1);
  }

  if (!connected) {
    printf("[mqtt] Timed out waiting for broker\n");
    return false;
  }
  return true;
}

bool mqtt_setup(const char *wifi_ssid, const char *wifi_pass,
                const char *broker_ip, const char *client_id) {
  strncpy(broker_ip_str, broker_ip, sizeof(broker_ip_str) - 1);
  strncpy(client_id_str, client_id, sizeof(client_id_str) - 1);
  if (!wifi_connect(wifi_ssid, wifi_pass))
    return false;
  if (!broker_connect())
    return false;
  return true;
}

bool mqtt_topic_subscribe(const char *topic, mqtt_receive_cb_t cb) {
  if (!connected) {
    printf("[mqtt] Not connected\n");
    return false;
  }
  user_receive_cb = cb;
  err_t err =
      mqtt_sub_unsub(client, topic, 0, sub_request_cb, (void *)topic, 1);
  if (err != ERR_OK) {
    printf("[mqtt] Subscribe error: %d\n", err);
    return false;
  }
  return true;
}

bool mqtt_send(const char *topic, const char *payload) {
  if (!connected) {
    printf("[mqtt] Not connected\n");
    return false;
  }
  err_t err =
      mqtt_publish(client, topic, payload, strlen(payload), 0, 0, pub_cb, NULL);
  if (err != ERR_OK) {
    printf("[mqtt] Publish error: %d\n", err);
    return false;
  }
  return true;
}

bool mqtt_send_event(const char *key, const char *value) {
  char topic[64];
  snprintf(topic, sizeof(topic), "events/%s", key);
  return mqtt_send(topic, value);
}

// Call every 1ms in main loop — dispatches pending messages safely
void mqtt_poll(void) {
  cyw43_arch_poll();

  if (message_pending && user_receive_cb) {
    message_pending = false;
    user_receive_cb(incoming_topic, incoming_payload);
  }
}

bool mqtt_is_connected(void) { return connected; }

void mqtt_reconnect(void) {
    printf("[mqtt] Reconnecting to broker...\n");
    connected = false;
    if (client) {
        mqtt_disconnect(client);      // ← cleanly close TCP first
        mqtt_client_free(client);
        client = NULL;
    }
    broker_connect();
}