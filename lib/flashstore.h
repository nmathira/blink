#ifndef FLASHSTORE_H
#define FLASHSTORE_H

#include <stdint.h>
#include <stddef.h>

#define ID_SIZE    16
#define NAME_SIZE  32

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char id[ID_SIZE];
    char name[NAME_SIZE];
} kv_record_t;



/**
 * Initialize the flash-backed KV store.
 * Must be called before any read/write.
 */
void flashstore_init(void);

/**
 * Read the name for a given ID.
 * Returns 0 on success, non-zero on failure (not found).
 */
int kv_read_from_id(const char *id, char *name_out, size_t name_bufsize);

/**
 * Write a record (id → name) to flash.
 * If the ID already exists, returns non-zero.
 * Returns 0 on success.
 */
int kv_write_record(const char *id, const char *name);

#ifdef __cplusplus
}
#endif

#endif // FLASHSTORE_H
