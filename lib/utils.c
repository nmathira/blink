#include "utils.h"
#include <stdio.h>   // for sprintf
#include <stdlib.h>

// Convert 4-byte UID into null-terminated hex string
void mfrc522_uid_to_string(MFRC522_T* mfrc, char* uid_str) {
    sprintf(uid_str, "%02X%02X%02X%02X",
            mfrc->uid.uidByte[0],
            mfrc->uid.uidByte[1],
            mfrc->uid.uidByte[2],
            mfrc->uid.uidByte[3]);
}

void random_string(char *buf, size_t length) {
    const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    const size_t max_index = sizeof(charset) - 2; // -2 to exclude null terminator

    for (size_t i = 0; i < length; i++) {
        buf[i] = charset[rand() % max_index];
    }
    buf[length] = '\0'; // null-terminate the string
}