#include "flashstore.h"
// #include "kvstore.h"   // pico-kvstore header
#include <string.h>
#include <stdio.h>

void flashstore_init(void) {
    kvs_init();
}

/**
 * Read name by ID
 */
int kv_read_from_id(const char *id, char *name_out, size_t name_bufsize) {
    int rc = kvs_get_str(id, name_out, name_bufsize);
    if (rc != KVSTORE_SUCCESS) {
        return -1; // not found / error
    }
    return 0; // success
}

/**
 * Write ID → Name
 */
int kv_write_record(const char *id, const char *name) {
    char tmp[NAME_SIZE + 1] = {0};

    // check if ID already exists
    int rc = kvs_get_str(id, tmp, sizeof(tmp));
    if (rc == KVSTORE_SUCCESS) {
        return -1; // already exists
    }

    // write new record
    rc = kvs_set(id, name, strlen(name) + 1); // +1 for null terminator
    if (rc != KVSTORE_SUCCESS) {
        return -2; // write error
    }

    return 0; // success
}
