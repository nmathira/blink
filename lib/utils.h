#ifndef UTILS_H
#define UTILS_H

#include "mfrc522.h"
#include <stddef.h>  // for size_t

typedef struct MFRC522_T MFRC522_T;     // <— add this
typedef struct MFRC522_T *MFRC522Ptr_t; // keep your pointer typedef


// Convert 4-byte UID into null-terminated hex string (needs 9 bytes)
void mfrc522_uid_to_string(MFRC522_T* mfrc, char* uid_str);

void random_string(char *buf, size_t length);

#endif // UTILS_H
