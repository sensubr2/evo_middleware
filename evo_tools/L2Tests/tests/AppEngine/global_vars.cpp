/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * This file contains global variables and simple stubs needed by AppEngine component for L2 testing.
 */

#include <stdint.h>
#include <stdlib.h>

/* Global variables needed by AppEngine component */
extern "C" {
#include "type.h"
#include "apitype.h"
#include "apiofs.h"

#define BOOTUP_SCREEN_SIZE (1)
unsigned short bootup_screen_size = BOOTUP_SCREEN_SIZE;
unsigned char bootup_screen[1];
FAT filesys[1] = {};

/*
 * API stubs - simple implementations for L2 testing
 * Note:
 * Simple stub implementations provided here for L2 testing purposes.
 */

}


