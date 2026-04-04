#include "utils.h"
#include <stdio.h> // for sprintf
#include <stdlib.h>

// Convert 4-byte UID into null-terminated hex string
void mfrc522_uid_to_string(MFRC522_T *mfrc, char *uid_str) {
  sprintf(uid_str, "%02X%02X%02X%02X", mfrc->uid.uidByte[0],
          mfrc->uid.uidByte[1], mfrc->uid.uidByte[2], mfrc->uid.uidByte[3]);
}

void random_string(char *buf, size_t length) {
  const char charset[] =
      "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
  const size_t max_index = sizeof(charset) - 2; // -2 to exclude null terminator

  for (size_t i = 0; i < length; i++) {
    buf[i] = charset[rand() % max_index];
  }
  buf[length] = '\0'; // null-terminate the string
}


bool parse_tap_response(const char *payload, TapResponse *out) {
    // Work on a copy since strtok modifies the string
    char buf[256];
    strncpy(buf, payload, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char *fields[6];
    int count = 0;

    char *token = strtok(buf, "|");
    while (token != NULL && count < 6) {
        // Trim leading space
        while (*token == ' ') token++;
        fields[count++] = token;
        token = strtok(NULL, "|");
    }

    if (count < 6) {
        printf("[parse] Expected 6 fields, got %d\n", count);
        return false;
    }

    strncpy(out->pico_id,        fields[0], sizeof(out->pico_id) - 1);
    strncpy(out->user_id,        fields[1], sizeof(out->user_id) - 1);
    strncpy(out->name,           fields[2], sizeof(out->name) - 1);
    strncpy(out->points,         fields[3], sizeof(out->points) - 1);
    strncpy(out->streak_score,   fields[4], sizeof(out->streak_score) - 1);
    strncpy(out->special_message,fields[5], sizeof(out->special_message) - 1);

    return true;
}