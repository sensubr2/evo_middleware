#include "stdafx.h"

#define NOTIFY_CHUNK        0x80000 /* send notification on each 512K */

static progress_callback* prog_cb = 0;
static char* user_data = 0;

static unsigned long notify_threshold = 0;

void set_progress_callback(progress_callback* cb, char* udata) {
    prog_cb = cb;
    user_data = udata;
}

void init_progress_notification() {
    notify_threshold = 0;
}


void check_and_notify(unsigned long byte_count) {
    if (!prog_cb) return;

    if (byte_count >= notify_threshold) {
        (*prog_cb)(byte_count, user_data);

        while(notify_threshold <= byte_count)
            notify_threshold += NOTIFY_CHUNK;
    }
}
