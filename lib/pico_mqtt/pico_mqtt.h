#ifndef PICO_MQTT_H
#define PICO_MQTT_H

#include <stdbool.h>

typedef void (*mqtt_receive_cb_t)(const char *topic, const char *payload);

bool mqtt_setup(const char *wifi_ssid, const char *wifi_pass,
                const char *broker_ip, const char *client_id);

bool mqtt_topic_subscribe(const char *topic, mqtt_receive_cb_t cb);
bool mqtt_send(const char *topic, const char *payload);
bool mqtt_send_event(const char *key, const char *value);
void mqtt_poll(void); // call this every 1ms in main loop
bool mqtt_is_connected(void);

void mqtt_reconnect(void);
// void on_command(const char *topic, const char *payload);

#endif
